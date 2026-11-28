//
// Created by luc on 2026-11-16.
//

#ifndef RESTEZ_HTTP_REQUEST_H
#define RESTEZ_HTTP_REQUEST_H

#include <map>
#include <string>
#include <vector>
#include "restez/http_methods.h"
#include "url.hpp"

  namespace restez {
  struct HttpHeader {
    const HttpMethod method;
    const Url url;
    const std::string version;
    const std::string host;
    const std::uint16_t port;
    const std::string user_agent;
    const std::vector<std::string> accept;
  };
  struct HttpBody {
    const std::map<std::string, std::vector<std::string>, std::less<>> request_metadata;
    const std::string body;
  };
  struct HttpRequest {
    const HttpHeader header;
    const HttpBody body;
  };
}  // namespace restez

#endif  // RESTEZ_HTTP_REQUEST_H
