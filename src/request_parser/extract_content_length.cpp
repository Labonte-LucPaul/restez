//
// Created by luc on 2026-11-25.
//

#include "extract_content_length.hpp"

#include <algorithm>
#include <charconv>
#include <ranges>

#include "get_header_field_value.hpp"

namespace restez::request_parser {

std::expected<std::size_t, BodyLengthError> extractContentLength(std::string_view header_chunk,
                                                                 const std::size_t max_body_size) {
  const auto value = getHeaderFieldValue(header_chunk, "content-length");
  if (!value.has_value()) {
    return std::unexpected(BodyLengthError::INVALID_HEADER);
  }
  if (!value->empty()) {
    std::size_t content_length{0};
    if (auto [ptr, ec] = std::from_chars(value->data(), value->data() + value->size(), content_length);
        ec != std::errc() || ptr != value->data() + value->size()) {
      return std::unexpected(BodyLengthError::INVALID_HEADER);
    }
    if (content_length > max_body_size) {
      return std::unexpected(BodyLengthError::PAYLOAD_TOO_LARGE);
    }
    return content_length;
  }
  return 0;
}
}  // namespace restez::request_parser