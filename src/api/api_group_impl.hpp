//
// Created by luc on 2026-12-17.
//

#ifndef RESTEZ_API_GROUPE_HPP
#define RESTEZ_API_GROUPE_HPP

#include <string>
#include <string_view>

#include "restez/api_types.h"

namespace restez::api {
class ApiDispatcher;

class ApiGroupImpl {
 public:
  ApiGroupImpl(restez::api::ApiDispatcher& dispatcher, const std::string& prefix, ApiOptions group_options = {});
  ~ApiGroupImpl() = default;

  ApiGroupImpl& registerGet(std::string_view uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroupImpl& registerPost(std::string_view uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroupImpl& registerPut(std::string_view uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroupImpl& registerDelete(std::string_view uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroupImpl& registerPatch(std::string_view uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});
  ApiGroupImpl& registerQuery(std::string_view uri, ApiDispatcherCallback_t callback, const ApiOptions& options = {});

  [[nodiscard]] ApiGroupImpl group(std::string_view prefix, const ApiOptions& sub_options = {}) const;

 private:
  ApiDispatcher& dispatcher_;
  std::string prefix_;
  ApiOptions group_options_;
};

}  // namespace restez::api

#endif  // RESTEZ_API_GROUPE_HPP
