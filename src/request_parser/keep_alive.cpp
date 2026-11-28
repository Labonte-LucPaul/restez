//
// Created by luc on 2026-11-26.
//

#include "keep_alive.hpp"

#include "../utility/string_manip.h"
#include "get_header_field_value.hpp"

namespace restez::request_parser {
bool keepAlive(std::string_view header_block) noexcept {
  using namespace std::literals;

  // HTTP/1.1 defaults to keep-alive; HTTP/1.0 defaults to close
  auto lines = header_block | std::views::split("\r\n"sv);
  auto it = lines.cbegin();
  if (it == lines.cend()) {
    return false;
  }

  const std::string_view request_line{*it};
  bool keep_alive = request_line.ends_with("HTTP/1.1"sv);

  const std::string connection = utility::toLower(getHeaderFieldValue(header_block, "Connection").value_or(""));
  for (const auto& value : utility::split(connection, ",")) {
    if (value == "close") {
      return false;
    }
    if (value == "keep-alive") {
      keep_alive = true;
    }
  }

  return keep_alive;
}
}  // namespace restez::request_parser