//
// Created by luc on 2026-11-16.
//

#include "../../include/restez/api_dispatcher.hpp"

#include <format>
#include <iostream>
#include <string>
#include <utility>

#include <log4lib/log4lib.hpp>

#include "../request_parser/serialize_http_response.hpp"
#include "restez/http_methods.h"
#include "restez/http_request.h"
#include "restez/http_response.hpp"
#include "restez/http_status_codes.h"

namespace restez {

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
      if (const auto it = entry.map.find(request.header.url.path); it != entry.map.end() && !it->second.isExpired(now)) {
        return it->second.timeout;
      }
    }
  }
  return std::nullopt;
}

HttpResponse ApiDispatcher::dispatch(const HttpRequest& request) const {
  const std::string& uri = request.header.url.path;

  std::string_view content_type{"text/plain"};
  if (const auto it = request.body.request_metadata.find("content-type");
      it != request.body.request_metadata.end() && !it->second.empty()) {
    content_type = it->second.front();
  }

  try {
    std::shared_ptr<const ApiDispatcherCallback_t> active_callback{nullptr};
    ApiCallbackMap* expired_map{nullptr};
    {
      std::shared_lock read_lock(mutex_);
      const auto entry =
        std::ranges::find_if(methods_, [&](const auto& e) { return e.method == request.header.method; });
      if (entry != methods_.end()) {
        if (const auto it = entry->map.find(uri); it != entry->map.end()) {
          if (!it->second.isExpired(std::chrono::steady_clock::now())) {
            active_callback = it->second.callback;
          }
          expired_map = &entry->map;
        }
      }
    }
    if (active_callback != nullptr) {
      return (*active_callback)(request);
    }
    if (expired_map != nullptr) {
      std::unique_lock write_lock(mutex_);
      if (const auto it = expired_map->find(uri); it != expired_map->end()) {
        expired_map->erase(it);
      }
      if (const auto it = allowed_methods.find(uri); it != allowed_methods.end()) {
        allowed_methods.erase(it);
      }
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

  } catch (const std::exception& e) {
    lfl::log::error(logger, "Invalid Server Error: {}", e.what());
    return HttpResponse{.status_code = HttpStatusCodes::INTERNAL_SERVER_ERROR,
                        .content_type = "text/plain",
                        .body = "Internal Server Error"};
  } catch (...) {
    lfl::log::error(logger, "Unknown exception");
    return HttpResponse{.status_code = HttpStatusCodes::INTERNAL_SERVER_ERROR,
                        .content_type = "text/plain",
                        .body = "Internal Server Error"};
  }

  const auto [content, body] =
    request_parser::contentTypeToReturn(content_type, toStatusText(HttpStatusCodes::NOT_FOUND));
  return HttpResponse{.status_code = HttpStatusCodes::NOT_FOUND, .content_type = content, .body = body};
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
      std::unique_lock lock(mutex_);
      auto shared_callback = std::make_shared<const ApiDispatcherCallback_t>(std::move(callback));
      const auto [it, inserted] = entry.map.try_emplace(
        uri, RouteEntry{.callback = std::move(shared_callback), .expires_at = expires_at, .timeout = options.timeout});
      if (!inserted && !it->second.isExpired(now)) {
        lfl::log::warning(logger, "Attempt overwriting registered API {} {}",
                          HTTP_METHOD_NAME.at(std::to_underlying(method)), uri);
        throw std::logic_error("Attempt overwriting registered API " + HTTP_METHOD_NAME.at(std::to_underlying(method)) +
                               " " + uri + "");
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

}  // namespace restez