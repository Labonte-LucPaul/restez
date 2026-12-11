//
// Created by luc on 2026-11-11.
//

#ifndef RESTEZ_STRING_MANIP_H
#define RESTEZ_STRING_MANIP_H
#include <algorithm>
#include <charconv>
#include <cstdint>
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
  if (str.empty()) {
    return {std::string{}};
  }
  return str | std::views::split(delimiter) |
         std::views::transform([](const auto&& word) { return std::string(trim(std::string_view(word))); }) |
         std::ranges::to<std::vector<std::string>>();
}

constexpr std::string_view asStringView(const std::span<const std::byte> bytes) noexcept {
  return {std::bit_cast<const char*>(bytes.data()), bytes.size()};
}

constexpr std::span<const std::byte> asBytes(std::string_view str) noexcept { return std::as_bytes(std::span(str)); }

[[nodiscard]] constexpr std::string urlDecode(std::string_view encoded_url, const bool plus_as_space) noexcept {
  std::string decoded_url;
  decoded_url.reserve(encoded_url.size());
  long next{0};
  for (const auto& [index, character] : encoded_url | std::views::enumerate) {
    if (character == '%' && index + 2 < std::ssize(encoded_url) && index >= next) {
      std::uint32_t value{0};
      const auto [ptr, ec] = std::from_chars(encoded_url.data() + index + 1, encoded_url.data() + index + 3, value, 16);
      if (ec == std::errc{} && ptr == encoded_url.data() + index + 3 && value <= 0x7f) {
        decoded_url.push_back(static_cast<char>(value));
        next = index + 3;
      }
    } else if (plus_as_space && character == '+') {
      decoded_url.push_back(' ');
      next = index + 1;
    }
    if (index >= next) {
      decoded_url.push_back(character);
      next = index + 1;
    }
  }
  return decoded_url;
}

}  // namespace restez::utility
#endif  // RESTEZ_STRING_MANIP_H
