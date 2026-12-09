//
// Created by luc on 2026-12-06.
//

#ifndef RESTEZ_MIDDLEWARE_HPP
#define RESTEZ_MIDDLEWARE_HPP

#include <memory>

#include <log4lib/log4libbase.hpp>
#include "../../src/middleware/next.hpp"

namespace restez::middleware {

Middleware_t requestLogger(const std::shared_ptr<lfl::Log4LibBase>& logger);
Middleware_t cors(const std::string& allowed_origin);
Middleware_t corsAllowAll();
Middleware_t bearerAuth(const std::string& expected_token, std::vector<std::string> public_paths = {"/health"});

[[nodiscard]] MiddlewarePtr_t make(Middleware_t mw);

}  // namespace restez::middleware

#endif  // RESTEZ_MIDDLEWARE_HPP
