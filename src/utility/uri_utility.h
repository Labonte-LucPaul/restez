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

}  // namespace restez::utility
#endif  // RESTEZ_URI_UTILITY_H
