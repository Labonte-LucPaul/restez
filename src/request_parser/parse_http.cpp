//
// Created by luc on 2026-11-08.
//

#include "parse_http.hpp"

#include <expected>
#include <ranges>

#include <restez/http_request.h>
#include <restez/url.hpp>

#include "../utility/string_manip.h"
#include "method_parser.h"
#include "restez/url.hpp"

namespace restez::request_parser {
using namespace std::string_view_literals;

std::expected<HttpRequest, ParseHttpError> ParseHttp::parseHttp(std::string_view raw_http) noexcept {
  const auto request_body_position = raw_http.find("\r\n\r\n"sv);
  if (request_body_position == std::string::npos) {
    return std::unexpected(ParseHttpError::INVALID_REQUEST);
  }

  const std::string_view header_part = raw_http.substr(0, request_body_position);
  const std::string_view body_part = raw_http.substr(request_body_position + 4);

  auto lines = header_part | std::views::split("\r\n"sv) |
               std::views::transform([](const auto&& line) { return std::string_view(line); });

  auto line_it = lines.begin();
  if (line_it == lines.end()) {
    return std::unexpected(ParseHttpError::INVALID_REQUEST);
  }

  // parse first line (<METHOD> <target_path> <version>)
  auto req_parts = *line_it | std::views::split(" "sv) | std::views::transform([](auto&& part) {
    return std::string_view(std::forward<decltype(part)>(part));
  }) | std::ranges::to<std::vector>();

  if (req_parts.size() != 3) {
    return std::unexpected(ParseHttpError::INVALID_REQUEST);
  }

  const auto method = parseMethod(req_parts.at(0));
  if (!method) {
    return std::unexpected(ParseHttpError::INVALID_METHOD);
  }
  const std::string target{utility::urlDecode(req_parts.at(1), false)};
  const std::string version{req_parts.at(2)};

  // Rest of header
  std::string host;
  std::uint16_t port{80};
  std::string user_agent;
  std::vector<std::string> accept;
  std::map<std::string, std::vector<std::string>, std::less<>> metadata;

  for (std::string_view line : lines | std::views::drop(1)) {
    auto colon_pos = line.find(':');
    if (colon_pos == std::string_view::npos) {
      return std::unexpected(ParseHttpError::INVALID_REQUEST);
    }

    const std::string key = utility::toLower(utility::trim(line.substr(0, colon_pos)));
    const std::string_view value = utility::trim(line.substr(colon_pos + 1));

    if (key == "host") {
      const auto [host_str, port_str] = utility::splitHalf(value, ":");
      host = host_str;
      if (port_str.empty()) {
        host = value;
      } else if (auto [ptr, ec] = std::from_chars(port_str.data(), port_str.data() + port_str.size(), port);
                 ec != std::errc()) {
        return std::unexpected(ParseHttpError::INVALID_PORT);
      }

    } else if (key == "user-agent") {
      user_agent = value;
    } else if (key == "accept") {
      const auto splitted_accept = utility::split(value, ",");
      accept.insert(accept.end(), splitted_accept.begin(), splitted_accept.end());
    } else {
      const auto splitted_metadata = utility::split(value, ",");
      metadata[key].insert(metadata[key].end(), splitted_metadata.begin(), splitted_metadata.end());
    }
  }

  const auto url = parseUrl(std::format(R"(http://{}:{}{})", host, port, target));
  if (!url) {
    return std::unexpected(ParseHttpError::INVALID_URL);
  }

  return HttpRequest{.header = HttpHeader{.method = *method,
                                          .url = *url,
                                          .version = version,
                                          .host = host,
                                          .port = port,
                                          .user_agent = user_agent,
                                          .accept = accept},
                     .body = HttpBody{.request_metadata = metadata, .body = std::string(body_part)},
                     .path_parameters = {}};
}

}  // namespace restez::request_parser
