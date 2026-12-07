//
// Created by luc on 2026-12-06.
//

#ifndef RESTEZ_NEXT_HPP
#define RESTEZ_NEXT_HPP

#include <functional>
#include <memory>

#include "next.hpp"
#include "restez/http_request.h"
#include "restez/http_response.hpp"

namespace restez::middleware {

class Next;

using ApiDispatcherCallback_t = std::move_only_function<HttpResponse(const HttpRequest&) const>;
using Middleware_t = std::move_only_function<HttpResponse(const HttpRequest&, const Next&) const>;
using MiddlewarePtr_t = std::shared_ptr<const Middleware_t>;

class Next final {
 public:

  Next() = default;
  Next(std::span<const MiddlewarePtr_t> chain, const ApiDispatcherCallback_t& terminator) noexcept;
  ~Next() noexcept = default;

  HttpResponse operator()(const HttpRequest& request) const;

 private:
  std::span<const MiddlewarePtr_t> chain_;
  const ApiDispatcherCallback_t& terminator_{nullptr};
};

}  // namespace restez::middleware

#endif  // RESTEZ_NEXT_HPP
