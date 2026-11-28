//
// Created by luc on 2026-11-11.
//

#ifndef RESTEZ_STRING_MANIP_H
#define RESTEZ_STRING_MANIP_H
#include <algorithm>
#include <ranges>
#include <string>
#include <vector>

namespace restez::utility {

constexpr std::string_view trim(std::string_view sv) {
  auto not_space = [](unsigned char c) { return !std::isspace(c); };
  const auto start = std::ranges::find_if(sv, not_space);
  const auto end = std::ranges::find_if(sv | std::views::reverse, not_space).base();
  if (start >= end) {
    return {};
  }

  const auto offset = static_cast<std::size_t>(std::distance(sv.begin(), start));
  const auto count = static_cast<std::size_t>(std::distance(start, end));
  return sv.substr(offset, count);
}

constexpr std::string toLower(std::string_view str) noexcept {
  return str | std::views::transform([](const unsigned char c) { return static_cast<char>(std::tolower(c)); }) |
         std::ranges::to<std::string>();
}

constexpr std::pair<std::string, std::string> splitHalf(const std::string_view str,
                                                        const std::string_view delimiter) noexcept {
  std::string first{};
  std::string second{};
  for (const auto word : std::views::split(str, delimiter)) {
    if (first.empty()) {
      first = std::string(word.data(), word.size());
    } else if (second.empty()) {
      second = std::string(word.data(), word.size());
    }
  }
  return {first, second};
}

constexpr std::vector<std::string> split(const std::string_view str, const std::string_view delimiter) noexcept {
  return str | std::views::split(delimiter) |
         std::views::transform([](const auto&& word) { return std::string(trim(std::string_view(word))); }) |
         std::ranges::to<std::vector<std::string>>();
}

constexpr std::string_view asStringView(const std::span<const std::byte> bytes) noexcept {
  return {std::bit_cast<const char*>(bytes.data()), bytes.size()};
}

constexpr std::span<const std::byte> asBytes(std::string_view str) noexcept { return std::as_bytes(std::span(str)); }

}  // namespace restez::utility
#endif  // RESTEZ_STRING_MANIP_H
