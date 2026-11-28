//
// Created by luc on 2026-11-16.
//

#ifndef RESTEZ_REQUEST_CALLBACK_H
#define RESTEZ_REQUEST_CALLBACK_H
#include <chrono>
#include <functional>
#include <optional>
#include <string_view>

#include "../../include/restez/http_request.h"
#include "../../include/restez/http_response.hpp"

namespace restez {
using RequestHandlerCallback_t = std::move_only_function<HttpResponse(std::string_view) const>;
using GetApiTimeoutCallback_t =
  std::move_only_function<std::optional<std::chrono::milliseconds>(const HttpRequest&) const>;
}  // namespace restez
#endif  // RESTEZ_REQUEST_CALLBACK_H
