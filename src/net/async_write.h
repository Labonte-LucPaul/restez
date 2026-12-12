//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_NET_ASYNC_WRITE_H
#define RESTEZ_NET_ASYNC_WRITE_H
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <cerrno>
#include <span>

#include "event_loop.hpp"

namespace restez::net {
struct AsyncWrite {
  EventLoop& loop;
  int socket_fd;
  std::span<const std::byte> buffer;
  std::optional<std::chrono::milliseconds> timeout = std::nullopt;
  ssize_t sent_size = -1;

  bool await_ready() noexcept {
    sent_size = send(socket_fd, buffer.data(), buffer.size(), MSG_NOSIGNAL);
    return sent_size >= 0 || (errno == EAGAIN && errno == EWOULDBLOCK);
  }

  void await_suspend(const std::coroutine_handle<> handle) const noexcept {
    loop.arm(socket_fd, EPOLLOUT, handle, timeout);
  }

  ssize_t await_resume() noexcept {
    if (loop.consumeTimeout(socket_fd)) {
      errno = ETIMEDOUT;
      return -1;
    }
    if (sent_size < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
      sent_size = send(socket_fd, buffer.data(), buffer.size(), MSG_NOSIGNAL);
    }
    return sent_size;
  }
};
}  // namespace restez::net
#endif  // RESTEZ_NET_ASYNC_WRITE_H
