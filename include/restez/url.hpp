//
// Created by luc on 2026-10-30.
//

#ifndef RESTEZ_URI_HPP
#define RESTEZ_URI_HPP

#include <cstdint>
#include <expected>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace restez {

struct QueryPair {
  std::string key;
  std::string value;
};

enum class UrlError : std::uint16_t {
  MISSING_SCHEME,
  MISSING_HOST,
  INVALID_PORT,
  INVALID_QUERY,
  INVALID_PATH,
  INVALID_URI,
  INVALID_ANCHOR,
};

struct Url final {
  const std::string absolute_url;
  const std::string scheme;
  const std::string host;
  const std::uint16_t port;
  const std::string path;
  const std::vector<std::string> path_splitted;
  const std::vector<QueryPair> query;
  const std::string anchor;

  friend std::ostream& operator<<(std::ostream& os, const Url& raw_url) { return os << raw_url.absolute_url; }
  [[nodiscard]] bool operator==(const Url&) const noexcept;
  [[nodiscard]] auto operator<=>(const Url& rhs) const noexcept { return absolute_url <=> rhs.absolute_url; }
  [[nodiscard]] bool operator==(const std::string_view& rhs) const noexcept { return path == rhs; }
  [[nodiscard]] auto operator<=>(const std::string_view& rhs) const noexcept { return path <=> rhs; }

  [[nodiscard]] std::optional<std::string_view> queryParameter(const std::string_view key) const noexcept;
  template <typename T>
  [[nodiscard]] std::optional<T> queryParameterAs(const std::string_view key) const noexcept;
};
template <typename T>
std::optional<T> Url::queryParameterAs(const std::string_view key) const noexcept {
  if (const auto value = queryParameter(key); value) {
    T t{};
    const auto [ptr, ec] = std::from_chars(value->data(), value->data() + value->size(), t);
    if (ec == std::errc{} || ptr == value->data() + value->size()) {
      return t;
    }
  }
  return std::nullopt;
}

/*
 * /FrontPage/, //FrontPage and /%46rontPage all miss the /FrontPage route.
 * Today that only causes a 404, but it becomes a bypass as soon as someone
 * adds per-route checks such as auth or rate limits. Normalise the path.
 */
[[nodiscard]] std::expected<Url, UrlError> parseUrl(std::string_view url) noexcept;

}  // namespace restez

#endif  // RESTEZ_URI_HPP
