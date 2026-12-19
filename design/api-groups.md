# C++23 Route Groups and Prefixes Implementation Guide

## Overview

The cleanest, zero-overhead C++23 design for route groups is a lightweight `RouteGroup` builder view returned by
`api->group("/prefix", group_options)`. It prepends the prefix, merges group-level `ApiOptions` (middlewares, timeout,
and expiration) with per-route `ApiOptions`, and forwards straight into `ApiDispatcher`.

Because `RouteGroup` resolves everything at registration time, there is **zero runtime lookup overhead** when serving
requests—grouped routes land in the exact same `exact_map` and `dynamic_routes` tables as top-level routes, and
sub-groups (`admin.group("/users", ...)`) compose naturally.

---

## 1. Path & `ApiOptions` Merging Helpers (`api_dispatcher.cpp`)

Normalizing slashes between a prefix (`"/admin"` or `"/admin/"`) and a sub-path (`"/stats"`, `"stats"`, or `"/"`)
prevents accidental double slashes (`"//stats"`) or missing slashes (`"/adminstats"`).

```cpp
// Helper in api_dispatcher.cpp (anonymous namespace)
namespace {

[[nodiscard]] std::string joinRoutePaths(std::string_view prefix, std::string_view path) {
  while (prefix.ends_with('/')) {
    prefix.remove_suffix(1);
  }
  while (path.starts_with('/')) {
    path.remove_prefix(1);
  }

  if (prefix.empty() && path.empty()) {
    return "/";
  }
  if (prefix.empty()) {
    return "/" + std::string(path);
  }
  if (path.empty()) {
    return std::string(prefix);
  }

  std::string full;
  full.reserve(prefix.size() + 1 + path.size());
  full.append(prefix);
  full.push_back('/');
  full.append(path);
  return full;
}

[[nodiscard]] ApiOptions mergeApiOptions(const ApiOptions& group_opts, const ApiOptions& route_opts) {
  // Concatenate group middlewares first, followed by route-specific middlewares
  std::vector<middleware::MiddlewarePtr_t> merged_mws;
  merged_mws.reserve(group_opts.middlewares.size() + route_opts.middlewares.size());
  merged_mws.insert(merged_mws.end(), group_opts.middlewares.begin(), group_opts.middlewares.end());
  merged_mws.insert(merged_mws.end(), route_opts.middlewares.begin(), route_opts.middlewares.end());

  // Route-specific timeout/expires_in overrides group default if provided
  return ApiOptions{
      .timeout = route_opts.timeout.has_value() ? route_opts.timeout : group_opts.timeout,
      .expires_in = route_opts.expires_in.has_value() ? route_opts.expires_in : group_opts.expires_in,
      .middlewares = std::move(merged_mws),
  };
}

}  // namespace
```

---

## 2. Define `RouteGroup` & `ApiDispatcher::group()` (`api_dispatcher.hpp`)

`RouteGroup` holds a reference to `ApiDispatcher&`, its accumulated prefix, and its group-level `ApiOptions` (preserving
all `const` fields in `ApiOptions`). Supporting nested `.group(...)` lets you build hierarchies like `/api/v1` ->
`/admin` -> `/users/{id}`.

```cpp
// In api_dispatcher.hpp
class RouteGroup {
 public:
  RouteGroup(ApiDispatcher& dispatcher, std::string prefix, ApiOptions group_options = {})
      : dispatcher_(dispatcher),
        prefix_(std::move(prefix)),
        group_options_(std::move(group_options)) {}

  RouteGroup& registerGet(std::string_view path, ApiDispatcherCallback_t callback,
                          const ApiOptions& options = {});
  RouteGroup& registerPost(std::string_view path, ApiDispatcherCallback_t callback,
                           const ApiOptions& options = {});
  RouteGroup& registerDelete(std::string_view path, ApiDispatcherCallback_t callback,
                             const ApiOptions& options = {});
  RouteGroup& registerPut(std::string_view path, ApiDispatcherCallback_t callback,
                          const ApiOptions& options = {});
  RouteGroup& registerPatch(std::string_view path, ApiDispatcherCallback_t callback,
                            const ApiOptions& options = {});

  // Supports nested sub-groups (e.g., v1.group("/admin", admin_opts))
  [[nodiscard]] RouteGroup group(std::string_view sub_prefix, const ApiOptions& sub_options = {}) const;

 private:
  ApiDispatcher& dispatcher_;
  std::string prefix_;
  ApiOptions group_options_;
};
```

Add `group(...)` to `ApiDispatcher`:

```cpp
class ApiDispatcher {
 public:
  // ... existing registerGet, registerPost, etc. ...

  [[nodiscard]] RouteGroup group(std::string prefix, ApiOptions group_options = {}) {
    return RouteGroup{*this, std::move(prefix), std::move(group_options)};
  }
  // ...
};
```

---

## 3. Implement `RouteGroup` Methods (`api_dispatcher.cpp`)

Each `RouteGroup::register*` method combines `prefix_` + `path` and `group_options_` + `options`, then delegates
directly to `dispatcher_`:

```cpp
RouteGroup& RouteGroup::registerGet(std::string_view path, ApiDispatcherCallback_t callback,
                                    const ApiOptions& options) {
  dispatcher_.registerGet(joinRoutePaths(prefix_, path), std::move(callback),
                          mergeApiOptions(group_options_, options));
  return *this;
}

RouteGroup& RouteGroup::registerPost(std::string_view path, ApiDispatcherCallback_t callback,
                                     const ApiOptions& options) {
  dispatcher_.registerPost(joinRoutePaths(prefix_, path), std::move(callback),
                           mergeApiOptions(group_options_, options));
  return *this;
}

RouteGroup& RouteGroup::registerDelete(std::string_view path, ApiDispatcherCallback_t callback,
                                       const ApiOptions& options) {
  dispatcher_.registerDelete(joinRoutePaths(prefix_, path), std::move(callback),
                             mergeApiOptions(group_options_, options));
  return *this;
}

RouteGroup& RouteGroup::registerPut(std::string_view path, ApiDispatcherCallback_t callback,
                                    const ApiOptions& options) {
  dispatcher_.registerPut(joinRoutePaths(prefix_, path), std::move(callback),
                          mergeApiOptions(group_options_, options));
  return *this;
}

RouteGroup& RouteGroup::registerPatch(std::string_view path, ApiDispatcherCallback_t callback,
                                      const ApiOptions& options) {
  dispatcher_.registerPatch(joinRoutePaths(prefix_, path), std::move(callback),
                            mergeApiOptions(group_options_, options));
  return *this;
}

RouteGroup RouteGroup::group(std::string_view sub_prefix, const ApiOptions& sub_options) const {
  return RouteGroup{
      dispatcher_,
      joinRoutePaths(prefix_, sub_prefix),
      mergeApiOptions(group_options_, sub_options),
  };
}
```

---

## 4. Usage Example (Nested Groups & Shared Auth/Timeouts)

```cpp
using namespace std::chrono_literals;

auto api = std::make_shared<restez::ApiDispatcher>();

// Public top-level route
api->registerGet("/health", [](const restez::HttpRequest&) {
  return restez::HttpResponse{.status_code = 200, .body = R"({"status":"ok"})"};
});

// Versioned API group "/api/v1"
auto v1 = api->group("/api/v1");

// Nested "/api/v1/admin" group: all routes inside inherit bearerAuth + 10s default timeout
auto admin = v1.group("/admin", restez::ApiOptions{
    .timeout = 10s,
    .middlewares = {
        restez::makeMiddleware(restez::middleware::bearerAuth("admin-secret")),
    },
});

admin
    .registerGet("/stats", [](const restez::HttpRequest&) {
      // Registers GET /api/v1/admin/stats with bearerAuth + 10s timeout
      return restez::HttpResponse{.status_code = 200, .body = R"({"active_users":42})"};
    })
    .registerDelete("/users/{id}", [](const restez::HttpRequest& req) {
      // Registers DELETE /api/v1/admin/users/{id} with bearerAuth + 10s timeout
      const auto id = req.pathParamAs<int>("id").value_or(0);
      return restez::HttpResponse{.status_code = 200, .body = std::format(R"({{"deleted":{}}})", id)};
    })
    .registerPost("/backup", [](const restez::HttpRequest&) {
      // Overrides group timeout to 60s while still inheriting bearerAuth
      return restez::HttpResponse{.status_code = 202, .body = R"({"backup":"started"})"};
    }, restez::ApiOptions{.timeout = 60s});
```
