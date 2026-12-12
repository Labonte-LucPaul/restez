//
// Created by luc on 2026-12-11.
//

#ifndef RESTEZ_API_TYPES_H
#define RESTEZ_API_TYPES_H

#include <chrono>
#include <functional>
#include <optional>
#include <string_view>
#include <vector>

#include "middleware.hpp"
#include "restez/http_request.h"
#include "restez/http_response.hpp"

namespace restez {

using ApiDispatcherCallback_t = std::move_only_function<HttpResponse(const HttpRequest&) const>;

struct TransparentStringHash {
  using is_transparent = void;
  std::size_t operator()(const std::string_view s) const noexcept { return std::hash<std::string_view>{}(s); }
};

struct ApiOptions final {
  const std::optional<std::chrono::milliseconds> timeout{std::nullopt};
  const std::optional<std::chrono::microseconds> expires_in{std::nullopt};
  const std::vector<middleware::MiddlewarePtr_t> middlewares{};
};
}  // namespace restez
#endif  // RESTEZ_API_TYPES_H
