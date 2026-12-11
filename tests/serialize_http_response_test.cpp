#include <gtest/gtest.h>

#include <restez/http_response.hpp>
#include <restez/http_status_codes.h>

#include "../src/request_parser/serialize_http_response.hpp"

using restez::HttpResponse;
using restez::HttpStatusCodes;
using restez::request_parser::contentTypeToReturn;
using restez::request_parser::serialize;

class SerializeHttpResponseSuite : public ::testing::Test {};

TEST_F(SerializeHttpResponseSuite, SerializeKeepAliveResponse_ExpectHttpResponseString) {
  const HttpResponse response{
    .status_code = HttpStatusCodes::OK,
    .content_type = "text/plain",
    .headers = {},
    .body = "hello",
  };

  const auto result = serialize(response, true);

  EXPECT_EQ(result,
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: 5\r\n"
            "Connection: keep-alive\r\n"
            "\r\n"
            "hello");
}

TEST_F(SerializeHttpResponseSuite, SerializeCloseResponse_ExpectConnectionClose) {
  const HttpResponse response{
    .status_code = HttpStatusCodes::NOT_FOUND,
    .content_type = "text/plain",
    .headers = {},
    .body = "missing",
  };

  const auto result = serialize(response, false);

  EXPECT_EQ(result,
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: 7\r\n"
            "Connection: close\r\n"
            "\r\n"
            "missing");
}

TEST_F(SerializeHttpResponseSuite, SerializeResponseWithCustomHeaders_ExpectHeadersIncluded) {
  const HttpResponse response{
    .status_code = HttpStatusCodes::CREATED,
    .content_type = "application/json",
    .headers = {{"Location", "/users/42"}, {"X-Request-Id", "abc"}},
    .body = R"({"id":42})",
  };

  const auto result = serialize(response, true);

  EXPECT_EQ(result,
            "HTTP/1.1 201 Created\r\n"
            "Content-Type: application/json\r\n"
            "Content-Length: 9\r\n"
            "Connection: keep-alive\r\n"
            "Location: /users/42\r\n"
            "X-Request-Id: abc\r\n"
            "\r\n"
            R"({"id":42})");
}

TEST_F(SerializeHttpResponseSuite, SerializeEmptyBody_ExpectZeroContentLength) {
  const HttpResponse response{
    .status_code = HttpStatusCodes::NO_CONTENT,
    .content_type = "text/plain",
    .headers = {},
    .body = "",
  };

  const auto result = serialize(response, false);

  EXPECT_EQ(result,
            "HTTP/1.1 204 No Content\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n"
            "\r\n");
}

TEST_F(SerializeHttpResponseSuite, ContentTypeToReturnJson_ExpectJsonErrorBody) {
  const auto [content_type, body] = contentTypeToReturn("application/json", "bad request");

  EXPECT_EQ(content_type, "application/json");
  EXPECT_EQ(body, R"({"error":"bad request"})");
}

TEST_F(SerializeHttpResponseSuite, ContentTypeToReturnJsonWithCharset_ExpectJsonErrorBody) {
  const auto [content_type, body] = contentTypeToReturn("application/json; charset=utf-8", "invalid");

  EXPECT_EQ(content_type, "application/json");
  EXPECT_EQ(body, R"({"error":"invalid"})");
}

TEST_F(SerializeHttpResponseSuite, ContentTypeToReturnNonJson_ExpectPlainText) {
  const auto [content_type, body] = contentTypeToReturn("text/plain", "bad request");

  EXPECT_EQ(content_type, "text/plain");
  EXPECT_EQ(body, "bad request");
}

TEST_F(SerializeHttpResponseSuite, ContentTypeToReturnEmptyContentType_ExpectPlainText) {
  const auto [content_type, body] = contentTypeToReturn("", "missing content type");

  EXPECT_EQ(content_type, "text/plain");
  EXPECT_EQ(body, "missing content type");
}
