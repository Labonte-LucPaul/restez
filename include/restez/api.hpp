//
// Created by luc on 2026-12-11.
//

#ifndef RESTEZ_API_HPP
#define RESTEZ_API_HPP

#include <memory>

#include "api_types.h"

namespace lfl {
class Log4LibBase;
}

namespace restez {
class ApiGroup;
namespace api {
class ApiDispatcher;
class ApiGroupImpl;
}  // namespace api

class Api final : public std::enable_shared_from_this<Api> {
 public:
  Api() noexcept;
  explicit Api(std::shared_ptr<lfl::Log4LibBase> logger) noexcept;
  ~Api() = default;
  Api(Api&&) = delete;
  Api& operator=(Api&&) = delete;
  Api(const Api&) = delete;
  Api& operator=(const Api&) = delete;

  Api& registerGet(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  Api& registerPost(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  Api& registerPut(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  Api& registerDelete(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  Api& registerPatch(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  Api& registerQuery(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  Api& registerMiddlewareNode(middleware::Middleware_t middleware);
  [[nodiscard]] ApiGroup group(const std::string& prefix, const ApiOptions& sub_options = {});

 private:
  friend class Serve;
  friend class ::restez::ApiGroup;
  std::shared_ptr<api::ApiDispatcher> dispatcher_{nullptr};
};

class ApiGroup final {
 public:
  ApiGroup(const std::shared_ptr<const Api>& api, const std::string& prefix, ApiOptions group_options = {});
  ~ApiGroup() = default;

  ApiGroup& registerGet(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroup& registerPost(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroup& registerPut(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroup& registerDelete(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroup& registerPatch(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroup& registerQuery(const std::string& uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  [[nodiscard]] ApiGroup group(const std::string& prefix, const ApiOptions& sub_options = {}) const;

 private:
  ApiGroup(std::shared_ptr<api::ApiGroupImpl> group, const std::shared_ptr<const Api>& api);
  std::shared_ptr<api::ApiGroupImpl> group_{nullptr};
  std::shared_ptr<const Api> api_{nullptr};
};
}  // namespace restez

#endif  // RESTEZ_API_HPP
