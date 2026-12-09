//
// Created by luc on 2026-11-16.
//

#ifndef RESTEZ_API_DISPATCHER_HPP
#define RESTEZ_API_DISPATCHER_HPP
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

#include <log4lib/log4libbase.hpp>

#include "../../src/middleware/next.hpp"
#include "http_methods.h"
#include "http_request.h"

namespace restez {
struct HttpRequest;
struct HttpResponse;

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

class ApiDispatcher final {
  struct RouteEntry {
    std::shared_ptr<const ApiDispatcherCallback_t> callback{nullptr};
    std::optional<std::chrono::steady_clock::time_point> expires_at{std::nullopt};
    std::optional<std::chrono::milliseconds> timeout{std::nullopt};
    std::vector<middleware::MiddlewarePtr_t> middlewares_{};

    [[nodiscard]] bool isExpired(const std::chrono::steady_clock::time_point now) const noexcept {
      return expires_at.has_value() && now >= *expires_at;
    }
    template <class T>
    auto operator()(T& r) const {
      return *callback(r);
    }
  };

  using ApiCallbackMap = std::unordered_map<std::string, RouteEntry, TransparentStringHash, std::equal_to<>>;

  struct RouteSegment {
    bool is_parameter{false};
    std::string value;
  };
  struct DynamicRoute {
    std::string pattern;
    std::vector<RouteSegment> segments{};
    RouteEntry entry{};
  };
  struct MethodEntry {
    explicit constexpr MethodEntry(const HttpMethod method) noexcept
      : method(method),
        name(HTTP_METHOD_NAME.at(std::to_underlying(method))) {}
    const HttpMethod method;
    const std::string_view name;
    ApiCallbackMap map{};
    std::vector<DynamicRoute> dynamic_routes{};
  };

 public:
  ApiDispatcher() = default;
  explicit ApiDispatcher(std::shared_ptr<lfl::Log4LibBase> logger);
  ~ApiDispatcher() = default;
  ApiDispatcher(ApiDispatcher&&) = delete;
  ApiDispatcher& operator=(ApiDispatcher&&) = delete;
  ApiDispatcher(const ApiDispatcher&) = delete;
  ApiDispatcher& operator=(const ApiDispatcher&) = delete;

  // callback must be thread safe! Add this to the documentation.
  ApiDispatcher& registerGet(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiDispatcher& registerPost(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiDispatcher& registerPut(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiDispatcher& registerDelete(const std::string& uri, ApiDispatcherCallback_t callback,
                                const ApiOptions& options = {});
  ApiDispatcher& registerPatch(const std::string& uri, ApiDispatcherCallback_t callback,
                               const ApiOptions& options = {});
  ApiDispatcher& registerQuery(const std::string& uri, ApiDispatcherCallback_t callback,
                               const ApiOptions& options = {});

  [[nodiscard]] std::optional<std::chrono::milliseconds> getRequestTimeout(const HttpRequest& request) const noexcept;
  HttpResponse dispatch(HttpRequest request) const;

  ApiDispatcher& registerMiddlewareNode(middleware::Middleware_t middleware);

 private:
  void registerApi(const HttpMethod& method, std::string uri, ApiDispatcherCallback_t callback,
                   const ApiOptions& options) const;
  void addAllowedMethod(HttpMethod method, const std::string& uri) const;
  [[nodiscard]] static std::vector<RouteSegment> parseRouteSegments(std::string_view pattern) noexcept;
  [[nodiscard]] static bool matchDynamicRoute(std::string_view uri, const std::vector<RouteSegment>& segments,
                                              PathParameters& out_parameters);
  void purgeExpired() const;

  mutable std::map<std::string, std::string, std::less<>> allowed_methods{};
  mutable std::array<MethodEntry, 6> methods_ = {MethodEntry(HttpMethod::GET),   MethodEntry(HttpMethod::POST),
                                                 MethodEntry(HttpMethod::PUT),   MethodEntry(HttpMethod::DELETE),
                                                 MethodEntry{HttpMethod::PATCH}, MethodEntry{HttpMethod::QUERY}};
  std::shared_ptr<lfl::Log4LibBase> logger{};
  mutable std::shared_mutex mutex_;
  mutable std::vector<std::shared_ptr<const middleware::Middleware_t>> middlewares_{};
};

}  // namespace restez

#endif  // RESTEZ_API_DISPATCHER_HPP
