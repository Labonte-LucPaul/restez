//
// Created by luc on 2026-11-15.
//

#include "../include/restez/serve.hpp"

#include "net/async_accept.h"
#include "net/server.hpp"

namespace restez {

Serve::Serve(std::uint16_t port, unsigned int thread_count, std::shared_ptr<const ApiDispatcher> dispatcher)
  : server_(std::make_unique<net::Server>(port, thread_count, std::move(dispatcher))) {}
Serve::~Serve() = default;

void Serve::run() const { server_->run(); }

void Serve::stop() const { server_->stop(); }

}  // namespace restez