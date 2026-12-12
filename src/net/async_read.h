//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_NET_ASYNC_READ_H
#define RESTEZ_NET_ASYNC_READ_H

#include <sys/epoll.h>
#include <sys/socket.h>
#include <cerrno>
#include <cstddef>
#include <span>

#include "event_loop.hpp"

namespace restez::net {
struct AsyncRead {
  EventLoop& loop;
  int socket_fd;
  std::span<std::byte> buffer;
  std::optional<std::chrono::milliseconds> timeout = std::nullopt;
  ssize_t received_size = -1;

  bool await_ready() noexcept {
    received_size = recv(socket_fd, buffer.data(), buffer.size(), 0);
    return received_size >= 0 || (errno != EAGAIN && errno != EWOULDBLOCK);
  }

  void await_suspend(const std::coroutine_handle<> handle) const noexcept {
    loop.arm(socket_fd, EPOLLIN, handle, timeout);
  }

  ssize_t await_resume() noexcept {
    if (loop.consumeTimeout(socket_fd)) {
      errno = ETIMEDOUT;
      return -1;
    }
    if (received_size < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
      received_size = recv(socket_fd, buffer.data(), buffer.size(), 0);
    }
    return received_size;
  }
};
}  // namespace restez::net
#endif  // RESTEZ_NET_ASYNC_READ_H
