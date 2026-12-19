//
// Created by luc on 2026-11-16.
//

#include "api_dispatcher.hpp"

#include <algorithm>
#include <format>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <syncstream>
#include <utility>

#include <log4lib/log4lib.hpp>

#include "../request_parser/serialize_http_response.hpp"
#include "../utility/string_manip.h"
#include "../utility/uri_utility.h"
#include "api_group_impl.hpp"
#include "restez/http_methods.h"
#include "restez/http_request.h"
#include "restez/http_response.hpp"
#include "restez/http_status_codes.h"

namespace {
[[nodiscard]] constexpr bool isDynamicPattern(const std::string_view pattern) noexcept { return pattern.contains('{'); }
}  // namespace

namespace restez::api {
using utility::urlDecode;

ApiDispatcher::ApiDispatcher(std::shared_ptr<lfl::Log4LibBase> logger) : logger(std::move(logger)) {}

ApiDispatcher& ApiDispatcher::registerGet(const std::string& uri, ApiDispatcherCallback_t callback,
                                          const ApiOptions& options) {
  registerApi(HttpMethod::GET, uri, std::move(callback), options);
  addAllowedMethod(HttpMethod::GET, uri);
  return *this;
}

ApiDispatcher& ApiDispatcher::registerPost(const std::string& uri, ApiDispatcherCallback_t callback,
                                           const ApiOptions& options) {
  registerApi(HttpMethod::POST, uri, std::move(callback), options);
  addAllowedMethod(HttpMethod::POST, uri);
  return *this;
}

ApiDispatcher& ApiDispatcher::registerDelete(const std::string& uri, ApiDispatcherCallback_t callback,
                                             const ApiOptions& options) {
  registerApi(HttpMethod::DELETE, uri, std::move(callback), options);
  addAllowedMethod(HttpMethod::DELETE, uri);
  return *this;
}

ApiDispatcher& ApiDispatcher::registerPut(const std::string& uri, ApiDispatcherCallback_t callback,
                                          const ApiOptions& options) {
  registerApi(HttpMethod::PUT, uri, std::move(callback), options);
  addAllowedMethod(HttpMethod::PUT, uri);
  return *this;
}

ApiDispatcher& ApiDispatcher::registerPatch(const std::string& uri, ApiDispatcherCallback_t callback,
                                            const ApiOptions& options) {
  registerApi(HttpMethod::PATCH, uri, std::move(callback), options);
  addAllowedMethod(HttpMethod::PATCH, uri);
  return *this;
}

ApiDispatcher& ApiDispatcher::registerQuery(const std::string& uri, ApiDispatcherCallback_t callback,
                                            const ApiOptions& options) {
  registerApi(HttpMethod::QUERY, uri, std::move(callback), options);
  addAllowedMethod(HttpMethod::QUERY, uri);
  return *this;
}

std::optional<std::chrono::milliseconds> ApiDispatcher::getRequestTimeout(const HttpRequest& request) const noexcept {
  const auto now = std::chrono::steady_clock::now();
  std::shared_lock read_lock(mutex_);
  for (const auto& entry : methods_) {
    if (entry.method == request.header.method) {
      if (const auto it = entry.map.find(request.header.url.path);
          it != entry.map.end() && !it->second.isExpired(now)) {
        return it->second.timeout;
      }
    }
  }
  return std::nullopt;
}

HttpResponse ApiDispatcher::dispatch(HttpRequest request) const {
  const std::string& uri = request.header.url.path;

  try {
    std::shared_ptr<const ApiDispatcherCallback_t> active_callback{nullptr};
    std::vector<std::shared_ptr<const middleware::Middleware_t>> global_middleware_pipeline;
    std::vector<std::shared_ptr<const middleware::Middleware_t>> api_middleware_pipeline;
    bool purge_expired{false};

    {
      std::shared_lock read_lock(mutex_);
      global_middleware_pipeline = middlewares_;

      const auto entry =
        std::ranges::find_if(methods_, [&](const auto& e) { return e.method == request.header.method; });
      if (entry != methods_.end()) {
        if (const auto it = entry->map.find(uri); it != entry->map.end()) {
          if (!it->second.isExpired(std::chrono::steady_clock::now())) {
            active_callback = it->second.callback;
            api_middleware_pipeline = it->second.middlewares_;
          } else {
            std::osyncstream(std::cerr) << "[DEBUG] uri.size()=" << uri.size() << " bytes:";
            for (unsigned char c : uri) {
              std::osyncstream(std::cerr) << " " << std::hex << static_cast<int>(c);
            }
            std::osyncstream(std::cerr) << std::dec << "\n";

            for (const auto& [k, _] : entry->map) {
              if (k.find("login") != std::string::npos) {
                std::osyncstream(std::cerr) << "  - key.size()=" << k.size() << " bytes:";
                for (unsigned char c : k) {
                  std::osyncstream(std::cerr) << " " << std::hex << static_cast<int>(c);
                }
                std::osyncstream(std::cerr) << std::dec << "\n";
              }
            }
            purge_expired = true;
          }
        } else {
          PathParameters parameters;
          const auto dynamic_route = std::ranges::find_if(
            entry->dynamic_routes, [&](const auto& e) { return matchDynamicRoute(uri, e.segments, parameters); });
          if (dynamic_route != entry->dynamic_routes.end() &&
              !dynamic_route->entry.isExpired(std::chrono::steady_clock::now())) {
            active_callback = dynamic_route->entry.callback;
            request.path_parameters = std::move(parameters);
            api_middleware_pipeline = dynamic_route->entry.middlewares_;
          } else {
            purge_expired = true;
          }
        }
      }
    }  // lock scope

    if (purge_expired) {
      purgeExpired();
    }
    const std::string content_type = utility::getContentType(request);
    const ApiDispatcherCallback_t terminator_handler = [this, &active_callback, &uri, api_middleware_pipeline,
                                                        content_type](const HttpRequest& req) {
      if (active_callback != nullptr) {
        middleware::Next api_middleware{api_middleware_pipeline, *active_callback};
        return api_middleware(req);
      }
      if (allowed_methods.contains(uri)) {
        const std::string allowed = allowed_methods.at(uri);
        const auto [content, body] =
          request_parser::contentTypeToReturn(content_type, toStatusText(HttpStatusCodes::METHOD_NOT_ALLOWED));
        return HttpResponse{.status_code = HttpStatusCodes::METHOD_NOT_ALLOWED,
                            .content_type = content,
                            .headers = {{"Allow", allowed}},
                            .body = body};
      }
      const auto [content, body] =
        request_parser::contentTypeToReturn(content_type, toStatusText(HttpStatusCodes::NOT_FOUND));
      return HttpResponse{
        .status_code = HttpStatusCodes::NOT_FOUND, .content_type = content, .headers = {}, .body = body};
    };

    const middleware::Next middleware{global_middleware_pipeline, terminator_handler};
    return middleware(request);

  } catch (const std::exception& e) {
    lfl::log::error(logger, "Invalid Server Error: {}", e.what());
    return HttpResponse{.status_code = HttpStatusCodes::INTERNAL_SERVER_ERROR,
                        .content_type = "text/plain",
                        .headers = {},
                        .body = "Internal Server Error"};
  } catch (...) {
    lfl::log::error(logger, "Unknown exception");
    return HttpResponse{.status_code = HttpStatusCodes::INTERNAL_SERVER_ERROR,
                        .content_type = "text/plain",
                        .headers = {},
                        .body = "Internal Server Error"};
  }
}

ApiDispatcher& ApiDispatcher::registerMiddlewareNode(middleware::Middleware_t middleware) {
  if (!middleware) {
    throw std::invalid_argument("middleware must be non-null");
  }
  auto middleware_ptr = std::make_shared<middleware::Middleware_t>(std::move(middleware));
  std::unique_lock lock{mutex_};
  middlewares_.emplace_back(middleware_ptr);
  return *this;
}

ApiGroupImpl ApiDispatcher::group(const std::string& prefix, const ApiOptions& group_options) {
  return ApiGroupImpl{*this, prefix, group_options};
}

void ApiDispatcher::registerApi(const HttpMethod& method, std::string uri, ApiDispatcherCallback_t callback,
                                const ApiOptions& options) const {
  if (!callback) {
    throw std::invalid_argument("callback must be non-null");
  }
  for (auto& entry : methods_) {
    if (entry.method == method) {
      std::optional<std::chrono::steady_clock::time_point> expires_at = std::nullopt;
      const auto now = std::chrono::steady_clock::now();
      if (options.expires_in.has_value()) {
        expires_at = now + *options.expires_in;
      }
      auto shared_callback = std::make_shared<const ApiDispatcherCallback_t>(std::move(callback));
      const RouteEntry route_entryRouteEntry{.callback = std::move(shared_callback),
                                             .expires_at = expires_at,
                                             .timeout = options.timeout,
                                             .middlewares_ = options.middlewares};

      std::unique_lock lock(mutex_);

      if (isDynamicPattern(uri)) {
        const auto it = std::ranges::find_if(entry.dynamic_routes,
                                             [&](const auto& e) { return e.pattern == uri && e.entry.isExpired(now); });
        if (it != entry.dynamic_routes.end()) {
          lfl::log::warning(logger, "Attempt overwriting dynamic registered API {} {}",
                            HTTP_METHOD_NAME.at(std::to_underlying(method)), uri);
          throw std::logic_error(std::format("Dynamic route already registered: {} {}",
                                             std::string(HTTP_METHOD_NAME.at(std::to_underlying(method))), uri));
        }
        auto segments = parseRouteSegments(uri);
        entry.dynamic_routes.emplace_back(uri, std::move(segments), route_entryRouteEntry);
      } else {
        const auto [it, inserted] = entry.map.try_emplace(uri, route_entryRouteEntry);
        if (!inserted && !it->second.isExpired(now)) {
          lfl::log::warning(logger, "Attempt overwriting registered API {} {}",
                            HTTP_METHOD_NAME.at(std::to_underlying(method)), uri);
          throw std::logic_error(std::format("Static route already registered: {} {}",
                                             std::string(HTTP_METHOD_NAME.at(std::to_underlying(method))), uri));
        }
      }
      lfl::log::info(logger, "Registered {} {}", HTTP_METHOD_NAME.at(std::to_underlying(method)), uri);
      return;
    }
  }
  throw std::invalid_argument("method not found");
}

void ApiDispatcher::addAllowedMethod(const HttpMethod method, const std::string& uri) const {
  if (const auto it = allowed_methods.find(uri); it != allowed_methods.end()) {
    const std::string& allowed_method = HTTP_METHOD_NAME.at(std::to_underlying(method));
    if (!it->second.contains(allowed_method)) {
      it->second += ", " + allowed_method;
    }
  } else {
    allowed_methods.try_emplace(uri, HTTP_METHOD_NAME.at(std::to_underlying(method)));
  }
}

std::vector<ApiDispatcher::RouteSegment> ApiDispatcher::parseRouteSegments(const std::string_view pattern) noexcept {
  using namespace std::literals;
  std::vector<RouteSegment> segments;

  for (const auto& part : pattern | std::views::split("/"sv)) {
    const std::string_view segment{part};
    if (segment.size() > 2 && segment.starts_with('{') && segment.ends_with('}')) {
      segments.emplace_back(true, std::string(segment.substr(1, segment.size() - 2)));
    } else {
      segments.emplace_back(false, std::string(segment));
    }
  }
  return segments;
}

bool ApiDispatcher::matchDynamicRoute(const std::string_view uri, const std::vector<RouteSegment>& segments,
                                      PathParameters& out_parameters) {
  out_parameters.clear();
  std::size_t validate_parsed{0};

  for (const auto& [index, segment] : uri | std::views::split('/') | std::views::enumerate) {
    if (index >= std::ssize(segments)) {
      return false;
    }

    const std::string_view request_segment{segment};

    if (const auto& expected_pattern = segments[index]; expected_pattern.is_parameter) {
      if (request_segment.empty()) {
        return false;
      }
      out_parameters.try_emplace(expected_pattern.value, urlDecode(request_segment, false));
    } else if (expected_pattern.value != urlDecode(request_segment, false)) {
      return false;
    }
    validate_parsed = index + 1;
  }
  return validate_parsed == segments.size();
}

void ApiDispatcher::purgeExpired() const {
  using namespace std::literals;
  const auto now = std::chrono::steady_clock::now();
  std::unique_lock lock(mutex_);
  for (auto& entry : methods_) {
    std::erase_if(entry.map, [now](const auto& e) { return e.second.isExpired(now); });
    std::erase_if(entry.dynamic_routes, [now](const auto& e) { return e.entry.isExpired(now); });

    for (auto& [uri, allowed] : allowed_methods) {
      if (!entry.map.contains(uri) && !std::ranges::contains(entry.dynamic_routes, uri, &DynamicRoute::pattern)) {
        allowed = allowed | std::views::split(", "sv) | std::views::transform([](const auto&& e) {
                    return std::string_view(&*e.begin(), std::ranges::distance(e));
                  }) |
                  std::views::filter([entry](std::string_view e) { return entry.name != e; }) |
                  std::views::join_with(", "sv) | std::ranges::to<std::string>();
      }
      if (allowed.empty()) {
        allowed_methods.erase(uri);
      }
    }
  }
}

}  // namespace restez::api