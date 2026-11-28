//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_REUSABLE_PORT_LISTENER_HPP
#define RESTEZ_REUSABLE_PORT_LISTENER_HPP
#include <cstdint>

namespace restez::net {

struct ReusablePortListener {
  [[nodiscard]] static int create(std::uint16_t port) noexcept;
};

}  // namespace restez::net

#endif  // RESTEZ_REUSABLE_PORT_LISTENER_HPP
