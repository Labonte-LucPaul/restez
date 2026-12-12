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
namespace api {
class ApiDispatcher;
}  // namespace api

class Api final {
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

 private:
  friend class Serve;
  std::shared_ptr<api::ApiDispatcher> dispatcher_{nullptr};
};

}  // namespace restez

#endif  // RESTEZ_API_HPP
