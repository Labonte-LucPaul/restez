//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_NET_ASYNC_ACCEPT_H
#define RESTEZ_NET_ASYNC_ACCEPT_H
#include <sys/epoll.h>
#include <sys/socket.h>

#include <cerrno>

#include "event_loop.hpp"
namespace restez::net {
struct AsyncAccept {
  EventLoop& loop;
  int server_socket{};
  int client_socket{-1};

  bool await_ready() noexcept {
    client_socket = accept4(server_socket, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC);
    return client_socket >= 0 || (errno != EAGAIN && errno != EWOULDBLOCK);
  }

  void await_suspend(const std::coroutine_handle<> handle) const noexcept { loop.arm(server_socket, EPOLLIN, handle); }

  int await_resume() noexcept {
    if (client_socket < 0) {
      client_socket = accept4(server_socket, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC);
    }
    return client_socket;
  }
};
}  // namespace restez::net
#endif  // RESTEZ_NET_ASYNC_ACCEPT_H
