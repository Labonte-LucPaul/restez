//
// Created by luc on 2026-11-15.
//

#include "client_handler.hpp"

#include <unistd.h>

#include <iostream>
#include <string>
#include <vector>

#include "../request_parser/extract_content_length.hpp"
#include "../request_parser/keep_alive.hpp"
#include "../request_parser/parse_http.hpp"
#include "../request_parser/serialize_http_response.hpp"
#include "../utility/string_manip.h"
#include "async_read.h"
#include "async_write.h"

namespace restez::net {
using namespace std::literals;
using namespace std::chrono_literals;

constexpr auto DEFAULT_IDLE_TIMEOUT{30s};
constexpr auto DEFAULT_BODY_TIMEOUT{5s};

DetachedTask ClientHandler::clientHandler(EventLoop& loop, const int client_fd,
                                          const RequestHandlerCallback_t& onRequest,
                                          const GetApiTimeoutCallback_t& getApiTimeout) noexcept {
  // assert(logger != nullptr && "The Logger is nullptr ");

  std::vector<std::byte> buffer;
  std::vector<std::byte> chunk(4096);

  std::optional<std::size_t> expected_total_size{std::nullopt};
  std::chrono::milliseconds current_body_timeout = DEFAULT_BODY_TIMEOUT;

  try {
    bool keep_alive{true};
    while (keep_alive) {
      while (true) {
        if (!expected_total_size.has_value()) {
          const std::string_view current_view = utility::asStringView(buffer);
          const auto header_end = current_view.find("\r\n\r\n"sv);
          if (header_end == std::string_view::npos) {
            break;
          }

          const std::string_view header_block = current_view.substr(0, header_end);
          const auto content_length = request_parser::extractContentLength(header_block);
          if (!content_length.has_value()) {
            keep_alive = false;
            using enum HttpStatusCodes;
            std::optional<HttpResponse> error_response;
            if (content_length.error() == request_parser::BodyLengthError::PAYLOAD_TOO_LARGE) {
              error_response.emplace(HttpResponse{.status_code = CONTENT_TOO_LARGE,
                                                  .content_type = "text/plain",
                                                  .headers = {},
                                                  .body = std::string(toStatusText(CONTENT_TOO_LARGE))});
            } else {
              error_response.emplace(HttpResponse{.status_code = BAD_REQUEST,
                                                  .content_type = "text/plain",
                                                  .headers = {},
                                                  .body = std::string(toStatusText(BAD_REQUEST))});
            }

            const std::string response_str = request_parser::serialize(error_response.value(), keep_alive);
            const std::span<const std::byte> out_bytes = utility::asBytes(response_str);
            size_t sent = 0;

            while (sent < out_bytes.size()) {
              const ssize_t w = co_await AsyncWrite{loop, client_fd, out_bytes.subspan(sent)};
              if (w <= 0) break;
              sent += static_cast<size_t>(w);
            }
            break;
          }

          current_body_timeout = DEFAULT_BODY_TIMEOUT;
          if (const auto request = request_parser::ParseHttp::parseHttp(current_view); request.has_value()) {
            if (const auto api_timeout = getApiTimeout(*request); api_timeout.has_value()) {
              current_body_timeout = api_timeout.value();
            }
          }

          keep_alive = request_parser::keepAlive(header_block);
          expected_total_size = header_end + 4 + *content_length;
          buffer.reserve(*expected_total_size);
        }
        if (buffer.size() < *expected_total_size) {
          break;
        }

        HttpResponse response = onRequest ? onRequest(utility::asStringView(buffer).substr(0, *expected_total_size))
                                          : HttpResponse{.status_code = HttpStatusCodes::INTERNAL_SERVER_ERROR,
                                                         .content_type = "application/text",
                                                         .headers = {},
                                                         .body = "No handler registered"};

        const std::string serialized_response = request_parser::serialize(response, keep_alive);
        const std::span<const std::byte> out_bytes = utility::asBytes(serialized_response);
        std::size_t sent = 0;
        while (sent < out_bytes.size()) {
          const ssize_t w = co_await AsyncWrite{loop, client_fd, out_bytes.subspan(sent)};
          if (w <= 0) {
            keep_alive = false;
            break;
          }
          sent += static_cast<std::size_t>(w);
        }
        buffer.erase(buffer.begin(), buffer.begin() + static_cast<std::ptrdiff_t>(*expected_total_size));
        expected_total_size.reset();
        current_body_timeout = DEFAULT_BODY_TIMEOUT;
        if (!keep_alive) {
          break;
        }
      }  // while(true)

      if (!keep_alive) {
        break;
      }

      const auto read_timeout = expected_total_size.has_value() ? current_body_timeout : DEFAULT_IDLE_TIMEOUT;
      const ssize_t n = co_await AsyncRead{loop, client_fd, chunk, read_timeout};
      if (n <= 0) {
        if (n < 0 && errno == ETIMEDOUT && !buffer.empty()) {
          const auto [content_type, body] =
            request_parser::contentTypeToReturn("text/plain", toStatusText(HttpStatusCodes::REQUEST_TIMEOUT));
          const HttpResponse timeout_response{
            .status_code = HttpStatusCodes::REQUEST_TIMEOUT, .content_type = content_type, .headers = {}, .body = body};

          const std::string serialized = request_parser::serialize(timeout_response, false);
          const std::span<const std::byte> out_bytes = utility::asBytes(serialized);
          std::size_t sent = 0;

          while (sent < out_bytes.size()) {
            const ssize_t w = co_await AsyncWrite{loop, client_fd, out_bytes.subspan(sent), 2s};
            if (w <= 0) {
              break;
            }
            sent += static_cast<std::size_t>(w);
          }
        }
        break;
      }

      const auto received = std::span{chunk}.first(static_cast<std::size_t>(n));
      buffer.insert(buffer.end(), received.begin(), received.end());
    }  // while (keep_alive)
    loop.remove(client_fd);
    close(client_fd);
  } catch (const std::exception& e) {
    // lfl::log::warning(logger, "ClientHandler: {}", e.what());
    loop.remove(client_fd);
    close(client_fd);
  }
}
}  // namespace restez::net