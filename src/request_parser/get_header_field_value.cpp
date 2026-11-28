//
// Created by luc on 2026-11-26.
//

#include "get_header_field_value.hpp"

#include <algorithm>
#include <optional>
#include <ranges>

#include "../utility/string_manip.h"

namespace restez::request_parser {
namespace {
constexpr auto equals = [](std::string_view a, std::string_view b) noexcept {
  return std::ranges::equal(
    a, b, [](unsigned char c1, unsigned char c2) noexcept { return std::tolower(c1) == std::tolower(c2); });
};
}  // namespace

std::optional<std::string_view> getHeaderFieldValue(std::string_view header_block,
                                                    std::string_view header_name) noexcept {
  using namespace std::literals;

  for (auto lines = header_block | std::views::split("\r\n"sv); const auto& line_range : lines | std::views::drop(1)) {
    const std::string_view line{line_range};
    const auto separator = line.find(':');
    if (separator == std::string_view::npos) {
      continue;
    }

    if (equals(line.substr(0, separator), header_name)) {
      std::string_view value = line.substr(separator + 1);
      const auto first = value.find_first_not_of(" \t"sv);
      if (first == std::string_view::npos) {
        return std::nullopt;
      }
      value = value.substr(first, value.find_last_not_of(" \t"sv) - first + 1);
      return value;
    }
  }
  return {""};
}
}  // namespace restez::request_parser