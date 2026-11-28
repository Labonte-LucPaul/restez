//
// Created by luc on 2026-11-25.
//

#ifndef RESTEZ_EXTRACT_CONTENT_LENGTH_HPP
#define RESTEZ_EXTRACT_CONTENT_LENGTH_HPP

#include <cstdint>
#include <expected>
#include <string_view>

namespace restez::request_parser {

enum class BodyLengthError { INVALID_HEADER, PAYLOAD_TOO_LARGE };
constexpr std::size_t DEFAULT_CONTENT_SIZE = 1024 * 1024 * 10;

std::expected<std::size_t, BodyLengthError> extractContentLength(std::string_view header_chunk,
                                                                 std::size_t = DEFAULT_CONTENT_SIZE);

}  // namespace restez::request_parser

#endif  // RESTEZ_EXTRACT_CONTENT_LENGTH_HPP
