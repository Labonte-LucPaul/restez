//
// Created by luc on 2026-11-26.
//

#ifndef RESTEZ_KEEP_ALIVE_HPP
#define RESTEZ_KEEP_ALIVE_HPP
#include <string_view>

namespace restez::request_parser {

bool keepAlive(std::string_view header_block) noexcept;

}  // namespace restez::request_parser

#endif  // RESTEZ_KEEP_ALIVE_HPP
