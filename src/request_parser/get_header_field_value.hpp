//
// Created by luc on 2026-11-26.
//

#ifndef RESTEZ_GET_HEADER_FIELD_VALUE_HPP
#define RESTEZ_GET_HEADER_FIELD_VALUE_HPP
#include <optional>
#include <string_view>

namespace restez::request_parser {

std::optional<std::string_view> getHeaderFieldValue(std::string_view header_block,
                                                    std::string_view header_name) noexcept;

}  // namespace restez::request_parser

#endif  // RESTEZ_GET_HEADER_FIELD_VALUE_HPP
