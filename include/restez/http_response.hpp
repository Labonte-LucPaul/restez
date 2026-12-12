//
// Created by luc on 2026-11-16.
//

#ifndef RESTEZ_HTTP_RESPONSE_HPP
#define RESTEZ_HTTP_RESPONSE_HPP
#include <restez/http_status_codes.h>
#include <map>
#include <string>

namespace restez {

struct HttpResponse {
  const HttpStatusCodes status_code;
  const std::string content_type;
  const std::map<std::string, std::string, std::less<>> headers;
  const std::string body;
};

}  // namespace restez

#endif  // RESTEZ_HTTP_RESPONSE_HPP
