//
// Created by luc on 2026-11-15.
//

#include "event_loop.hpp"

#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cstring>
#include <exception>
#include <iostream>
#include <stop_token>
#include <syncstream>

namespace restez::net {
constexpr int MAX_WAIT_TIMEOUT = -1;

EventLoop::EventLoop()
  : event_poll_file_descriptor_(epoll_create1(EPOLL_CLOEXEC)),
    stop_event_fd_(eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC)) {
  epoll_event event{.events = EPOLLIN, .data = {.fd = stop_event_fd_}};
  epoll_ctl(event_poll_file_descriptor_, EPOLL_CTL_ADD, stop_event_fd_, &event);
}
EventLoop::~EventLoop() {
  close(stop_event_fd_);
  close(event_poll_file_descriptor_);
}

void EventLoop::arm(int file_descriptor, std::uint32_t events, std::coroutine_handle<> handle,
                    std::optional<Duration> timeout) {
  cancelTimer(file_descriptor);
  timed_out_file_descriptors_.erase(file_descriptor);

  waiters_.insert_or_assign(file_descriptor, handle);
  if (timeout) {
    const auto deadline = Clock::now() + *timeout;
    timers_.emplace(deadline, file_descriptor);
    file_descriptor_deadlines_.insert_or_assign(file_descriptor, deadline);
  }
  epoll_event event{.events = events | EPOLLONESHOT, .data = {.fd = file_descriptor}};
  if (epoll_ctl(event_poll_file_descriptor_, EPOLL_CTL_MOD, file_descriptor, &event) < 0) {
    epoll_ctl(event_poll_file_descriptor_, EPOLL_CTL_ADD, file_descriptor, &event);
  }
}

void EventLoop::remove(int file_descriptor) {
  cancelTimer(file_descriptor);
  timed_out_file_descriptors_.erase(file_descriptor);
  waiters_.erase(file_descriptor);
  epoll_ctl(event_poll_file_descriptor_, EPOLL_CTL_DEL, file_descriptor, nullptr);
}

bool EventLoop::consumeTimeout(int file_descriptor) noexcept {
  return timed_out_file_descriptors_.erase(file_descriptor) > 0;
}

void EventLoop::run(const std::stop_token& stop_token) {
  std::stop_callback stop_callback{stop_token, [this]() { stop(); }};

  if (stop_token.stop_requested()) {
    return;
  }

  std::array<epoll_event, 128> events{};
  while (!stop_token.stop_requested() && running_.load(std::memory_order_acquire)) {
    const int timeout_ms = nextTimeoutMs();
    const auto num_events =
      epoll_wait(event_poll_file_descriptor_, events.data(), static_cast<int>(events.size()), timeout_ms);
    std::osyncstream(std::cerr) << "[EventLoop] epoll_wait() returned " << num_events << std::endl;
    if (num_events < 0) {
      if (errno == EINTR) {
        continue;
      }
      break;
    }
    for (const auto& [event, data] : std::span{events}.first(static_cast<std::size_t>(num_events))) {
      const int fd = data.fd;
      if (fd == stop_event_fd_) {
        return;
      }

      if (auto waiter = waiters_.find(fd); waiter != waiters_.end()) {
        cancelTimer(fd);
        auto handler = waiter->second;
        waiters_.erase(waiter);
        if (handler && !handler.done()) {
          handler.resume();
        }
      }
    }
    processExpiredtimers();
  }
  std::osyncstream(std::cerr) << "[EventLoop] run() exited" << std::endl;
}

void EventLoop::stop() {
  std::osyncstream(std::cerr) << "[EventLoop] stop() called" << std::endl;
  if (running_.exchange(false, std::memory_order_acq_rel)) {
    std::uint64_t value = 1;
    const auto response = write(stop_event_fd_, &value, sizeof(value));
    if (response < 0) {
      std::osyncstream(std::cerr) << "[EventLoop] write() failed: " << std::strerror(errno) << std::endl;
    }
  }
}

void EventLoop::cancelTimer(int file_descriptor) noexcept {
  if (const auto fd = file_descriptor_deadlines_.find(file_descriptor); fd != file_descriptor_deadlines_.end()) {
    timers_.erase({fd->second, file_descriptor});
    file_descriptor_deadlines_.erase(fd);
  }
}

int EventLoop::nextTimeoutMs() const noexcept {
  if (timers_.empty()) {
    return MAX_WAIT_TIMEOUT;
  }
  const auto now = Clock::now();
  const auto next_timer = timers_.begin()->first;
  if (next_timer <= now) {
    return 0;
  }
  const auto diff = std::chrono::duration_cast<Duration>(next_timer - now).count();
  return static_cast<int>(std::min<long long>(diff, std::numeric_limits<int>::max()));
}

void EventLoop::processExpiredtimers() {
  const auto now = Clock::now();
  while (!timers_.empty() && timers_.begin()->first <= now) {
    const auto fd = timers_.begin()->second;
    timers_.erase(timers_.begin());
    file_descriptor_deadlines_.erase(fd);

    if (const auto it = waiters_.find(fd); it != waiters_.end()) {
      timed_out_file_descriptors_.insert(fd);
      auto handler = it->second;
      waiters_.erase(it);
      if (handler && !handler.done()) {
        handler.resume();
      }
    }
  }
}

}  // namespace restez::net