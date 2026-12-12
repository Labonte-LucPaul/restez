//
// Created by luc on 2026-11-08.
//

#ifndef RESTEZ_METHOD_PARSER_H
#define RESTEZ_METHOD_PARSER_H

#include <expected>
#include <format>
#include <string>
#include <utility>
#include "restez/http_methods.h"

namespace restez::request_parser {
constexpr std::expected<HttpMethod, std::string> parseMethod(std::string_view method) noexcept {
  [[likely]]
  if (method == "GET") {
    return HttpMethod::GET;
  }
  if (method == "POST") {
    return HttpMethod::POST;
  }
  if (method == "PUT") {
    return HttpMethod::PUT;
  }
  if (method == "DELETE") {
    return HttpMethod::DELETE;
  }
  if (method == "PATCH") {
    return HttpMethod::PATCH;
  }
  if (method == "HEAD") {
    return HttpMethod::HEAD;
  }
  if (method == "OPTIONS") {
    return HttpMethod::OPTIONS;
  }
  if (method == "TRACE") {
    return HttpMethod::TRACE;
  }
  if (method == "CONNECT") {
    return HttpMethod::CONNECT;
  }
  [[unlikely]] return std::unexpected(std::format("Invalid method '{}'", method));
}

constexpr std::expected<std::string, std::string> deparseMethod(const HttpMethod& method) noexcept {
  switch (method) {
    case HttpMethod::GET:
      return "GET";
    case HttpMethod::POST:
      return "POST";
    case HttpMethod::PUT:
      return "PUT";
    case HttpMethod::DELETE:
      return "DELETE";
    case HttpMethod::PATCH:
      return "PATCH";
    case HttpMethod::HEAD:
      return "HEAD";
    case HttpMethod::OPTIONS:
      return "OPTIONS";
    case HttpMethod::TRACE:
      return "TRACE";
    case HttpMethod::CONNECT:
      return "CONNECT";
    case HttpMethod::QUERY:
      return "QUERY";
    default:;
  }
  return std::unexpected(std::format("Invalid method '{}'", static_cast<int>(std::to_underlying(method))));
}
}  // namespace restez::request_parser
#endif  // RESTEZ_METHOD_PARSER_H
