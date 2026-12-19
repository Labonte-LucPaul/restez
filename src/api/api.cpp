//
// Created by luc on 2026-12-11.
//

#include "../../include/restez/api.hpp"
#include "api_dispatcher.hpp"
#include "api_group_impl.hpp"
#include "log4lib/log4libbase.hpp"

namespace restez {

Api::Api() noexcept : dispatcher_(std::make_shared<api::ApiDispatcher>()) {}

Api::Api(std::shared_ptr<lfl::Log4LibBase> logger) noexcept
  : dispatcher_(std::make_shared<api::ApiDispatcher>(std::move(logger))) {}

Api& Api::registerGet(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  dispatcher_->registerGet(uri, std::move(callback), options);
  return *this;
}
Api& Api::registerPost(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  dispatcher_->registerPost(uri, std::move(callback), options);
  return *this;
}
Api& Api::registerPut(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  dispatcher_->registerPut(uri, std::move(callback), options);
  return *this;
}
Api& Api::registerDelete(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  dispatcher_->registerDelete(uri, std::move(callback), options);
  return *this;
}
Api& Api::registerPatch(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  dispatcher_->registerPatch(uri, std::move(callback), options);
  return *this;
}
Api& Api::registerQuery(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  dispatcher_->registerQuery(uri, std::move(callback), options);
  return *this;
}
Api& Api::registerMiddlewareNode(middleware::Middleware_t middleware) {
  dispatcher_->registerMiddlewareNode(std::move(middleware));
  return *this;
}

ApiGroup Api::group(const std::string& prefix, const ApiOptions& sub_options) {
  return ApiGroup{shared_from_this(), prefix, sub_options};
}

ApiGroup::ApiGroup(const std::shared_ptr<const Api>& api, const std::string& prefix, ApiOptions group_options)
  : group_(std::make_shared<api::ApiGroupImpl>(*api->dispatcher_, prefix, group_options)),
    api_(api) {}

ApiGroup& ApiGroup::registerGet(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  group_->registerGet(uri, std::move(callback), options);
  return *this;
}
ApiGroup& ApiGroup::registerPost(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  group_->registerPost(uri, std::move(callback), options);
  return *this;
}
ApiGroup& ApiGroup::registerPut(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  group_->registerPut(uri, std::move(callback), options);
  return *this;
}
ApiGroup& ApiGroup::registerDelete(const std::string& uri, ApiDispatcherCallback_t callback,
                                   const ApiOptions& options) {
  group_->registerDelete(uri, std::move(callback), options);
  return *this;
}
ApiGroup& ApiGroup::registerPatch(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  group_->registerPatch(uri, std::move(callback), options);
  return *this;
}
ApiGroup& ApiGroup::registerQuery(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options) {
  group_->registerQuery(uri, std::move(callback), options);
  return *this;
}

ApiGroup ApiGroup::group(const std::string& prefix, const ApiOptions& sub_options) const {
  auto g = group_->group(prefix, sub_options);
  return ApiGroup{std::make_shared<api::ApiGroupImpl>(std::move(g)), api_};
}

ApiGroup::ApiGroup(std::shared_ptr<api::ApiGroupImpl> group, const std::shared_ptr<const Api>& api)
  : group_(std::move(group)),
    api_(api) {}

}  // namespace restez