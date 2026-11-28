//
// Created by luc on 2026-11-08.
//

#ifndef RESTEZ_HTTP_METHODS_H
#define RESTEZ_HTTP_METHODS_H

#include <array>
#include <cstdint>

namespace restez {
enum class HttpMethod : std::uint8_t {
  GET,
  POST,
  PUT,
  DELETE,
  PATCH,
  HEAD,
  OPTIONS,
  TRACE,
  CONNECT,
  QUERY,
};

constexpr std::array<std::string, 10> HTTP_METHOD_NAME = {"GET",  "POST",    "PUT",   "DELETE",  "PATCH",
                                                          "HEAD", "OPTIONS", "TRACE", "CONNECT", "QUERY"};

}  // namespace restez
#endif  // RESTEZ_HTTP_METHODS_H
