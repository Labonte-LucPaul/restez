//
// Created by luc on 2026-12-06.
//

#include "next.hpp"

namespace restez::middleware {

Next::Next(const std::span<const MiddlewarePtr_t> chain, const ApiDispatcherCallback_t& terminator) noexcept
  : chain_(chain),
    terminator_(terminator) {}

HttpResponse Next::operator()(const HttpRequest& request) const {
  if (chain_.empty()) {
    return terminator_(request);
  }
  const auto& current = *chain_.front();
  return current(request, Next{chain_.subspan(1), terminator_});
}

}  // namespace restez::middleware