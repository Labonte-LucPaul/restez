//
// Created by luc on 2026-11-16.
//

#ifndef RESTEZ_HTTP_REQUEST_H
#define RESTEZ_HTTP_REQUEST_H

#include <map>
#include <string>
#include <vector>
#include "restez/http_methods.h"
#include "url.hpp"

namespace restez {
using PathParameters = std::map<std::string_view, std::string_view, std::less<>>;

struct HttpHeader {
  const HttpMethod method;
  const Url url;
  const std::string version;
  const std::string host;
  const std::uint16_t port;
  const std::string user_agent;
  const std::vector<std::string> accept;
};

struct HttpBody {
  const std::map<std::string, std::vector<std::string>, std::less<>> request_metadata;
  const std::string body;
};

struct HttpRequest {
  const HttpHeader header;
  const HttpBody body;
  PathParameters path_parameters;

  [[nodiscard]] std::optional<std::string_view> pathParameter(const std::string_view key) const noexcept {
    if (const auto it = path_parameters.find(key); it != path_parameters.end()) {
      return it->second;
    }
    return std::nullopt;
  }

  template <typename T>
  [[nodiscard]] std::optional<T> pathParameterAs(const std::string_view key) const noexcept {
    const auto raw_parameter = pathParameter(key);
    if (!raw_parameter) {
      return std::nullopt;
    }
    T parameter{};
    const auto [ptr, ec] =
      std::from_chars(raw_parameter->data(), raw_parameter->data() + raw_parameter->size(), parameter);
    if (ec != std::errc() || ptr != raw_parameter->data() + raw_parameter->size()) {
      return std::nullopt;
    }
    return parameter;
  }
};
}  // namespace restez

#endif  // RESTEZ_HTTP_REQUEST_H
