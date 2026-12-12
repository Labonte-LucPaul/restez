//
// Created by luc on 2026-10-30.
//

#include "../../include/restez/url.hpp"

#include <ostream>
#include <ranges>
#include <string>
#include <string_view>

#include "../utility/string_manip.h"

namespace restez {
using utility::urlDecode;

namespace {
std::vector<std::string> pathSplitted(const std::string_view path) noexcept {
  using std::operator""sv;
  std::vector<std::string> v;
  constexpr auto token{"/"sv};
  for (const auto word : std::views::split(path, token)) {
    if (!word.empty()) {
      v.emplace_back(word.data(), word.size());
    }
  }
  v.shrink_to_fit();
  return v;
}
}  // namespace

std::optional<std::string_view> Url::queryParameter(const std::string_view key) const noexcept {
  if (const auto it = std::ranges::find_if(query, [&key](const auto& pair) { return pair.key == key; });
      it != query.end()) {
    return it->value;
  }
  return std::nullopt;
}

std::expected<Url, UrlError> parseUrl(const std::string_view url) noexcept {
  std::string uri;
  std::string scheme;
  std::string host;
  std::uint16_t port{0};
  std::string path;
  std::vector<QueryPair> query;

  const auto scheme_end = url.find("://");
  if (scheme_end == std::string_view::npos) {
    return std::unexpected(UrlError::MISSING_SCHEME);
  }
  scheme = url.substr(0, scheme_end);
  const std::string_view remaining = url.substr(scheme_end + 3);

  const auto path_start = remaining.find_first_of("/?#");
  std::string_view authority;

  if (path_start == std::string_view::npos) {
    authority = remaining;
    path = "/";
  } else {
    authority = remaining.substr(0, path_start);
    path = remaining.substr(path_start);
    if (path.ends_with('/') && path.size() > 1) {
      path.pop_back();
    }
  }

  if (authority.empty()) {
    return std::unexpected(UrlError::MISSING_HOST);
  }

  if (const auto port_colon = authority.find(':'); port_colon != std::string_view::npos) {
    host = authority.substr(0, port_colon);
    const std::string_view port_str = authority.substr(port_colon + 1);

    std::uint16_t parsed_port{0};
    if (auto [ptr, ec] = std::from_chars(port_str.data(), port_str.data() + port_str.size(), parsed_port);
        ec != std::errc()) {
      return std::unexpected(UrlError::INVALID_PORT);
    }
    port = parsed_port;
  } else {
    host = authority;
    if (scheme == "https")
      port = 443;
    else if (scheme == "http")
      port = 80;
  }

  std::string anchor;
  if (const auto anchor_pos = path.find('#'); anchor_pos != std::string_view::npos) {
    anchor = urlDecode(std::string_view{path}.substr(anchor_pos + 1), true);
    if (anchor.empty()) {
      return std::unexpected(UrlError::INVALID_ANCHOR);
    }
    path = path.substr(0, anchor_pos);
  }

  if (const auto query_pos = path.find('?'); query_pos != std::string_view::npos) {
    const auto query_str = path.substr(query_pos + 1);
    for (const auto& pair : utility::split(query_str, "&")) {
      if (const auto& [key, value] = utility::splitHalf(pair, "="); !key.empty()) {
        query.push_back({.key = urlDecode(key, true), .value = urlDecode(value, true)});
      }
    }
    query.shrink_to_fit();
    path = path.substr(0, query_pos);
  }
  const auto path_splitted = pathSplitted(std::string_view{path});
  return Url{.absolute_url = std::string(url),
             .scheme = scheme,
             .host = host,
             .port = port,
             .path = path,
             .path_splitted = path_splitted,
             .query = query,
             .anchor = anchor};
}

bool Url::operator==(const Url& rhs) const noexcept { return absolute_url == rhs.absolute_url; }

}  // namespace restez