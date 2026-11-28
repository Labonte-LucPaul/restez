//
// Created by luc on 2026-11-16.
//

#include "serialize_http_response.hpp"

#include <restez/http_status_codes.h>

#include <format>
#include <utility>

namespace restez::request_parser {
std::string serialize(const HttpResponse& response, const bool keep_alive) {
  std::string_view status_text = toStatusText(response.status_code);

  std::string response_str =
    std::format("HTTP/1.1 {} {}\r\n", std::to_underlying(response.status_code), status_text);

  response_str += std::format("Content-Type: {}\r\n", response.content_type);
  response_str += std::format("Content-Length: {}\r\n", response.body.size());
  response_str += std::format("Connection: {}\r\n", keep_alive ? "keep-alive" : "close");

  for (const auto& [key, value] : response.headers) {
    response_str += std::format("{}: {}\r\n", key, value);
  }
  response_str += std::format("\r\n{}", response.body);
  return response_str;
}

std::pair<std::string, std::string> contentTypeToReturn(const std::string_view request_content_type,
                                                                  std::string_view message) {
  if (request_content_type.starts_with("application/json")) {
    return {"application/json", std::format(R"({{"error":"{}"}})", message)};
  }
  return {"text/plain", std::format("{}", message)};
}

}  // namespace restez::request_parser
