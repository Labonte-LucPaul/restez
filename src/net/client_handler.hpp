//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_CLIENT_HANDLER_HPP
#define RESTEZ_CLIENT_HANDLER_HPP

#include "../request_parser/request_handler_callback.h"
#include "event_loop.hpp"
#include "task.h"

namespace restez::net {
struct ClientHandler {
  static DetachedTask clientHandler(EventLoop& loop, int client_fd, const RequestHandlerCallback_t& onRequest,
                                    const GetApiTimeoutCallback_t& getApiTimeout) noexcept;
};

}  // namespace restez::net

#endif  // RESTEZ_CLIENT_HANDLER_HPP
