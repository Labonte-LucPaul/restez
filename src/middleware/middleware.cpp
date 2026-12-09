//
// Created by luc on 2026-12-06.
//

#include "../../include/restez/middleware.hpp"

#include <cassert>
#include <log4lib/log4lib.hpp>
#include "../request_parser/serialize_http_response.hpp"

namespace restez::middleware {

Middleware_t requestLogger(const std::shared_ptr<lfl::Log4LibBase>& logger) {
  assert(logger != nullptr && "Logger must be initialized");
  return [logger](const HttpRequest& request, const Next& next) {
    const auto start = std::chrono::steady_clock::now();
    auto response = next(request);
    const auto end = std::chrono::steady_clock::now();
    lfl::log::debug(logger, "Request {} took {} ns", request.header.url.path,
                    std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
    return response;
  };
}

Middleware_t cors(const std::string& allowed_origin) {
  return [origin = allowed_origin](const HttpRequest& request, const Next& next) {
    if (request.header.method == HttpMethod::OPTIONS) {
      return HttpResponse{.status_code = HttpStatusCodes::NO_CONTENT,
                          .content_type = "text/plain",
                          .headers = {{"Access-Control-Allow-Origin", origin},
                                      {"Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS"}},
                          .body = {}};
    }
    HttpResponse response = next(request);
    auto headers = response.headers;
    headers.insert_or_assign("Access-Control-Allow-Origin", origin);
    return HttpResponse{.status_code = response.status_code,
                        .content_type = response.content_type,
                        .headers = std::move(headers),
                        .body = response.body};
  };
}

Middleware_t corsAllowAll() { return cors("*"); }

Middleware_t bearerAuth(const std::string& expected_token, std::vector<std::string> public_paths) {
  return [token = std::move(expected_token), excluded = std::move(public_paths)](const HttpRequest& request,
                                                                                 const Next& next) {
    if (request.header.method == HttpMethod::OPTIONS) {
      return next(request);
    }
    for (const auto& path : excluded) {
      if (request.header.url.path == path) {
        return next(request);
      }
    }

    const auto auth_it = request.body.request_metadata.find("authorization");
    constexpr std::string_view prefix = "Bearer ";
    std::string_view content_type{"text/plain"};
    if (const auto it = request.body.request_metadata.find("content-type");
        it != request.body.request_metadata.end() && !it->second.empty()) {
      content_type = it->second.front();
    }
    const auto [content, body] =
      request_parser::contentTypeToReturn(content_type, toStatusText(HttpStatusCodes::UNAUTHORIZED));
    auto tmp = auth_it->second.front();
    if (auth_it == request.body.request_metadata.end() || !auth_it->second.front().starts_with(prefix) ||
        std::string_view{auth_it->second.front()}.substr(prefix.size()) != token) {
      return HttpResponse{.status_code = HttpStatusCodes::UNAUTHORIZED,
                          .content_type = content,
                          .headers = {{"WWW-Authenticate", R"(Bearer realm="restez")"}},
                          .body = body};
    }
    return next(request);
  };
}

MiddlewarePtr_t make(Middleware_t mw) { return std::make_shared<const Middleware_t>(std::move(mw)); }

}  // namespace restez::middleware
