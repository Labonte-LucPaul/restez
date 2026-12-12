//
// Created by luc on 2026-11-15.
//

#include "reusable_port_listener.hpp"

#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <exception>

namespace restez::net {
int ReusablePortListener::create(const std::uint16_t port) noexcept {
  int socket_fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
  int option = 1;
  setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));
  setsockopt(socket_fd, SOL_SOCKET, SO_REUSEPORT, &option, sizeof(option));

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  address.sin_addr.s_addr = htonl(INADDR_ANY);

  if (bind(socket_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
    assert(false && "Reusable Port Listener Bind");
    // std::terminate();
  }
  if (listen(socket_fd, SOMAXCONN) < 0) {
    assert(false && "Reusable Port Listener");
    // std::terminate();
  }
  return socket_fd;
}

}  // namespace restez::net
