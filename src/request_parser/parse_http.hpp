//
// Created by luc on 2026-11-08.
//

#ifndef RESTEZ_PARSE_HTTP_HPP
#define RESTEZ_PARSE_HTTP_HPP
#include <expected>
#include <string>
#include <string_view>
#include <vector>

#include "restez/http_methods.h"

namespace restez {
struct HttpRequest;
}
namespace restez::request_parser {

enum class ParseHttpError : std::uint16_t {
  INVALID_HTTP_VERSION,
  INVALID_METHOD,
  INVALID_URL,
  INVALID_HOST,
  INVALID_PORT,
  INVALID_USER_AGENT,
  INVALID_ACCEPT,
  INVALID_PATH,
  INVALID_QUERY,
  INVALID_BODY,
  INVALID_REQUEST,
  UNKNOWN,
};

using SplittedRequest = std::vector<std::string>;

class ParseHttp final {
   public:
   ParseHttp() = default;
   ~ParseHttp() = default;

  [[nodiscard]] static std::expected<HttpRequest, ParseHttpError> parseHttp(std::string_view raw_http) noexcept;
};

} // namespace restez::request_parser


#endif  // RESTEZ_PARSE_HTTP_HPP
