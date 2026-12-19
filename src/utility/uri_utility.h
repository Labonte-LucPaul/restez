//
// Created by luc on 2026-12-11.
//

#ifndef RESTEZ_URI_UTILITY_H
#define RESTEZ_URI_UTILITY_H

#include <string>

#include "restez/http_request.h"

namespace restez::utility {

constexpr std::string getContentType(const HttpRequest& request) {
  std::string content_type{"text/plain"};
  if (const auto it = request.body.request_metadata.find("content-type");
      it != request.body.request_metadata.end() && !it->second.empty()) {
    content_type = it->second.front();
  }
  return content_type;
}

[[nodiscard]] constexpr std::string joinRoutePaths(std::string_view prefix, std::string_view path) {
  while (prefix.starts_with('/')) prefix.remove_prefix(1);
  while (prefix.ends_with('/')) prefix.remove_suffix(1);
  while (path.starts_with('/')) path.remove_prefix(1);
  while (path.ends_with('/')) path.remove_suffix(1);

  if (prefix.empty() && path.empty()) return "/";
  if (prefix.empty()) return "/" + std::string(path);
  if (path.empty()) return "/" + std::string(prefix);

  return "/" + std::string(prefix) + "/" + std::string(path);
}

}  // namespace restez::utility
#endif  // RESTEZ_URI_UTILITY_H
