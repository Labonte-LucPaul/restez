//
// Created by luc on 2026-12-17.
//

#include "api_group_impl.hpp"

#include <algorithm>
#include "../utility/uri_utility.h"
#include "api_dispatcher.hpp"

namespace {
[[nodiscard]] restez::ApiOptions mergeApiOptions(const restez::ApiOptions& group_options,
                                                 const restez::ApiOptions& route_options) {
  std::vector<restez::middleware::MiddlewarePtr_t> merged_middlewares;
  merged_middlewares.reserve(group_options.middlewares.size() + route_options.middlewares.size());
  merged_middlewares.insert(merged_middlewares.end(), group_options.middlewares.begin(),
                            group_options.middlewares.end());
  merged_middlewares.insert(merged_middlewares.end(), route_options.middlewares.begin(),
                            route_options.middlewares.end());

  return restez::ApiOptions{
    .timeout = route_options.timeout.has_value() ? route_options.timeout.value() : group_options.timeout,
    .expires_in = route_options.expires_in.has_value() ? route_options.expires_in.value() : group_options.expires_in,
    .middlewares = std::move(merged_middlewares)};
}
}  // namespace

namespace restez::api {
ApiGroupImpl::ApiGroupImpl(restez::api::ApiDispatcher& dispatcher, const std::string& prefix, ApiOptions group_options)
  : dispatcher_(dispatcher),
    prefix_(prefix),
    group_options_(std::move(group_options)) {}

ApiGroupImpl& ApiGroupImpl::registerGet(const std::string_view uri, ApiDispatcherCallback_t callback,
                                        const ApiOptions& options) {
  dispatcher_.registerGet(utility::joinRoutePaths(prefix_, uri), std::move(callback),
                          mergeApiOptions(group_options_, options));
  return *this;
}

ApiGroupImpl& ApiGroupImpl::registerPost(const std::string_view uri, ApiDispatcherCallback_t callback,
                                         const ApiOptions& options) {
  dispatcher_.registerPost(utility::joinRoutePaths(prefix_, uri), std::move(callback),
                           mergeApiOptions(group_options_, options));
  return *this;
}

ApiGroupImpl& ApiGroupImpl::registerPut(const std::string_view uri, ApiDispatcherCallback_t callback,
                                        const ApiOptions& options) {
  dispatcher_.registerPut(utility::joinRoutePaths(prefix_, uri), std::move(callback),
                          mergeApiOptions(group_options_, options));
  return *this;
}

ApiGroupImpl& ApiGroupImpl::registerDelete(const std::string_view uri, ApiDispatcherCallback_t callback,
                                           const ApiOptions& options) {
  dispatcher_.registerDelete(utility::joinRoutePaths(prefix_, uri), std::move(callback),
                             mergeApiOptions(group_options_, options));
  return *this;
}

ApiGroupImpl& ApiGroupImpl::registerPatch(const std::string_view uri, ApiDispatcherCallback_t callback,
                                          const ApiOptions& options) {
  dispatcher_.registerPatch(utility::joinRoutePaths(prefix_, uri), std::move(callback),
                            mergeApiOptions(group_options_, options));
  return *this;
}

ApiGroupImpl& ApiGroupImpl::registerQuery(const std::string_view uri, ApiDispatcherCallback_t callback,
                                          const ApiOptions& options) {
  dispatcher_.registerQuery(utility::joinRoutePaths(prefix_, uri), std::move(callback),
                            mergeApiOptions(group_options_, options));
  return *this;
}

ApiGroupImpl ApiGroupImpl::group(const std::string_view prefix, const ApiOptions& sub_options) const {
  return ApiGroupImpl{dispatcher_, utility::joinRoutePaths(prefix_, prefix),
                      mergeApiOptions(group_options_, sub_options)};
}

}  // namespace restez::api