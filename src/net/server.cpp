//
// Created by luc on 2026-11-15.
//

#include "server.hpp"

#include <iostream>
#include <syncstream>

#include "../request_parser/parse_http.hpp"
#include "../request_parser/request_handler_callback.h"
#include "../request_parser/serialize_http_response.hpp"
#include "async_accept.h"
#include "client_handler.hpp"
#include "event_loop.hpp"
#include "restez/http_request.h"
#include "reusable_port_listener.hpp"
#include "task.h"

namespace {

restez::net::ScopedTask acceptLoop(restez::net::EventLoop& loop, int server_socket,
                                   const restez::RequestHandlerCallback_t& callback,
                                   const restez::GetApiTimeoutCallback_t& apiTimeoutCallback) noexcept {
  while (true) {
    int client_fd = co_await restez::net::AsyncAccept{loop, server_socket};
    if (client_fd >= 0) {
      restez::net::ClientHandler::clientHandler(loop, client_fd, callback, apiTimeoutCallback);
    }
  }
}
}  // namespace

namespace restez::net {
Server::Server() noexcept : port_(80), worker_count_(std::thread::hardware_concurrency()) {}
Server::Server(const std::uint16_t port, const unsigned int worker_count,
               std::shared_ptr<const api::ApiDispatcher> dispatcher)
  : port_(port),
    worker_count_(worker_count),
    dispatcher_(std::move(dispatcher)) {}
Server::~Server() noexcept { stop(); }

void Server::run() {
  shutdown_.store(false, std::memory_order_release);
  for (unsigned int i = 0; i < worker_count_; ++i) {
    workers_.emplace_back([this](const std::stop_token& stop_token) {
      EventLoop loop;
      const int server_socket = ReusablePortListener::create(port_);
      const RequestHandlerCallback_t callback = [this](std::string_view request) {
        if (const auto req = restez::request_parser::ParseHttp::parseHttp(request); req) {
          return dispatcher_->dispatch(*req);
        }
        return HttpResponse{.status_code = HttpStatusCodes::BAD_REQUEST,
                            .content_type = "text/plain",
                            .headers = {},
                            .body = std::string{toStatusText(HttpStatusCodes::BAD_REQUEST)}};
      };
      const GetApiTimeoutCallback_t api_timeout_callback = [this](const HttpRequest& request) {
        return dispatcher_->getRequestTimeout(request);
      };

      ScopedTask acceptor = acceptLoop(loop, server_socket, callback, api_timeout_callback);
      loop.run(stop_token);

      loop.remove(server_socket);
      close(server_socket);
    });
  }
}

void Server::stop() {
  if (shutdown_.load(std::memory_order_acquire)) {
    return;
  }
  shutdown_.store(true, std::memory_order_release);
  for (auto& worker : workers_) {
    worker.request_stop();
  }
  workers_.clear();
  std::osyncstream(std::cerr) << "[Server] Server stopped" << std::endl;
}
}  // namespace restez::net