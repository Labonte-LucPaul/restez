//
// Created by luc on 2026-11-16.
//

#ifndef RESTEZ_SERIALIZE_HTTP_RESPONSE_HPP
#define RESTEZ_SERIALIZE_HTTP_RESPONSE_HPP
#include <string>

#include "restez/http_response.hpp"

namespace restez::request_parser {
[[nodiscard]] std::string serialize(const HttpResponse& response, const bool keep_alive);
[[nodiscard]] std::pair<std::string, std::string> contentTypeToReturn(std::string_view request_content_type,
                                                                      std::string_view message);
}  // namespace restez::request_parser

#endif  // RESTEZ_SERIALIZE_HTTP_RESPONSE_HPP
