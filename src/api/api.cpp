//
// Created by luc on 2026-12-11.
//

#include "../../include/restez/api.hpp"
#include "api_dispatcher.hpp"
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

}  // namespace restez