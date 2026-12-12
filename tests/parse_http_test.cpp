//
// Created by luc on 2026-11-08.
//

#include <gtest/gtest.h>
#include <string>

#include "../src/request_parser/parse_http.hpp"
#include "restez/http_methods.h"
#include "restez/http_request.h"

constexpr auto HTTP_GET_START_LINE{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTT_GET_PORT{"GET / HTTP/1.1\r\nHost: perdu.com:8080\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};

constexpr auto HTTP_POST_REQUEST{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\nContent-Type: "
  "application/json\r\ncontent-type: application/text\r\nContent-Length: 345\r\n\r\n{\"data\": \"ABC123\"}"};
constexpr auto HTTP_POST_REQUEST_MULTI_CONTENT_TYPE{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\nContent-Type: application/json, "
  "application/text\r\nContent-Length: 345\r\n\r\n{\"data\": \"ABC123\"}"};

constexpr auto HTTP_GET_WITH_QUERY{
  "GET /api/users?id=123&name=test HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTTP_PUT_REQUEST{
  "PUT /api/users/123 HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\nContent-Type: "
  "application/json\r\nContent-Length: 28\r\n\r\n{\"name\": \"updated_user\"}"};
constexpr auto HTTP_DELETE_REQUEST{
  "DELETE /api/users/123 HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTTP_PATCH_REQUEST{
  "PATCH /api/users/123 HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\nContent-Type: "
  "application/json\r\nContent-Length: 20\r\n\r\n{\"age\": \"30\"}"};
constexpr auto HTTP_HEAD_REQUEST{
  "HEAD / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTTP_OPTIONS_REQUEST{
  "OPTIONS / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTTP_MULTIPLE_ACCEPT{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: application/json\r\nAccept: "
  "application/xml\r\nAccept: text/html\r\n\r\n"};
constexpr auto HTTP_MULTIPLE_ACCEPT_ONE_LINE{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: application/json,"
  "application/xml,text/html\r\n\r\n"};
constexpr auto HTTP_GET_ENCODED_URI{
  "GET /%46rontPage HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTTP_GET_TRAILING_SLASH_URI{
  "GET /FrontPage/ HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};

class ParseHttpSuite : public ::testing::Test {};

TEST_F(ParseHttpSuite, ParseStartLine_ExpectFirstLineParsed) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_GET_START_LINE);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::GET);
  EXPECT_EQ(result->header.url, "/");
  EXPECT_EQ(result->header.version, "HTTP/1.1");
}

TEST_F(ParseHttpSuite, ParsePort_PortDifferentThanHttp) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTT_GET_PORT);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.port, 8080);
  EXPECT_EQ(result->header.host, "perdu.com");
}

TEST_F(ParseHttpSuite, ParsePostRequest_ExpectRequestStructure) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_POST_REQUEST);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::POST);
  EXPECT_EQ(result->header.url, "/");
  EXPECT_EQ(result->header.version, "HTTP/1.1");

  ASSERT_FALSE(result->body.request_metadata.empty());
  ASSERT_EQ(result->body.request_metadata.size(), 2);
  ASSERT_TRUE(result->body.request_metadata.contains("content-type"));
  EXPECT_EQ(result->body.request_metadata.at("content-type").front(), "application/json");
  EXPECT_EQ(result->body.request_metadata.at("content-type").back(), "application/text");

  EXPECT_FALSE(result->body.body.empty());
  EXPECT_EQ(result->body.body, "{\"data\": \"ABC123\"}");
}

TEST_F(ParseHttpSuite, ParsePostRequestMultipleConetntTypeOneLine_ExpectRequestStructure) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_POST_REQUEST_MULTI_CONTENT_TYPE);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::POST);
  EXPECT_EQ(result->header.url, "/");
  EXPECT_EQ(result->header.version, "HTTP/1.1");

  ASSERT_FALSE(result->body.request_metadata.empty());
  ASSERT_EQ(result->body.request_metadata.size(), 2);
  ASSERT_TRUE(result->body.request_metadata.contains("content-type"));
  EXPECT_EQ(result->body.request_metadata.at("content-type").front(), "application/json");
  EXPECT_EQ(result->body.request_metadata.at("content-type").back(), "application/text");

  EXPECT_FALSE(result->body.body.empty());
  EXPECT_EQ(result->body.body, "{\"data\": \"ABC123\"}");
}

TEST_F(ParseHttpSuite, ParseGetWithQuery_ExpectQueryParsed) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_GET_WITH_QUERY);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::GET);
  EXPECT_EQ(result->header.url, "/api/users");
  ASSERT_EQ(result->header.url.query.size(), 2);
  EXPECT_EQ(result->header.url.query[0].key, "id");
  EXPECT_EQ(result->header.url.query[0].value, "123");
  EXPECT_EQ(result->header.url.query[1].key, "name");
  EXPECT_EQ(result->header.url.query[1].value, "test");
  EXPECT_EQ(result->header.version, "HTTP/1.1");
}

TEST_F(ParseHttpSuite, ParsePutRequest_ExpectRequestStructure) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_PUT_REQUEST);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::PUT);
  EXPECT_EQ(result->header.url, "/api/users/123");
  EXPECT_EQ(result->header.version, "HTTP/1.1");

  ASSERT_TRUE(result->body.request_metadata.contains("content-type"));
  EXPECT_EQ(result->body.request_metadata.at("content-type").front(), "application/json");
  EXPECT_FALSE(result->body.body.empty());
  EXPECT_EQ(result->body.body, "{\"name\": \"updated_user\"}");
}

TEST_F(ParseHttpSuite, ParseDeleteRequest_ExpectRequestStructure) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_DELETE_REQUEST);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::DELETE);
  EXPECT_EQ(result->header.url, "/api/users/123");
  EXPECT_EQ(result->header.version, "HTTP/1.1");
  EXPECT_TRUE(result->body.body.empty());
}

TEST_F(ParseHttpSuite, ParsePatchRequest_ExpectRequestStructure) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_PATCH_REQUEST);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::PATCH);
  EXPECT_EQ(result->header.url, "/api/users/123");
  EXPECT_EQ(result->header.version, "HTTP/1.1");

  ASSERT_TRUE(result->body.request_metadata.contains("content-type"));
  EXPECT_EQ(result->body.request_metadata.at("content-type").front(), "application/json");
  EXPECT_FALSE(result->body.body.empty());
  EXPECT_EQ(result->body.body, "{\"age\": \"30\"}");
}

TEST_F(ParseHttpSuite, ParseHeadRequest_ExpectRequestStructure) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_HEAD_REQUEST);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::HEAD);
  EXPECT_EQ(result->header.url, "/");
  EXPECT_EQ(result->header.version, "HTTP/1.1");
}

TEST_F(ParseHttpSuite, ParseOptionsRequest_ExpectRequestStructure) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_OPTIONS_REQUEST);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::OPTIONS);
  EXPECT_EQ(result->header.url, "/");
  EXPECT_EQ(result->header.version, "HTTP/1.1");
}

TEST_F(ParseHttpSuite, ParseMultipleAcceptHeaders_ExpectMultipleAcceptValues) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_MULTIPLE_ACCEPT);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::GET);
  ASSERT_EQ(result->header.accept.size(), 3);
  EXPECT_EQ(result->header.accept[0], "application/json");
  EXPECT_EQ(result->header.accept[1], "application/xml");
  EXPECT_EQ(result->header.accept[2], "text/html");
}

TEST_F(ParseHttpSuite, ParseMultipleAcceptHeadersOneLine_ExpectMultipleAcceptValues) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_MULTIPLE_ACCEPT_ONE_LINE);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::GET);
  ASSERT_EQ(result->header.accept.size(), 3);
  EXPECT_EQ(result->header.accept[0], "application/json");
  EXPECT_EQ(result->header.accept[1], "application/xml");
  EXPECT_EQ(result->header.accept[2], "text/html");
}

TEST_F(ParseHttpSuite, ParseEncodedUri_ExpectMatch) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_GET_ENCODED_URI);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::GET);
  EXPECT_EQ(result->header.url, "/FrontPage");
  EXPECT_EQ(result->header.version, "HTTP/1.1");
}

TEST_F(ParseHttpSuite, ParseTrailerSlashdUri_ExpectMatch) {
  const auto result = restez::request_parser::ParseHttp::parseHttp(HTTP_GET_TRAILING_SLASH_URI);
  ASSERT_TRUE(result);
  EXPECT_EQ(result->header.method, restez::HttpMethod::GET);
  EXPECT_EQ(result->header.url, "/FrontPage");
  EXPECT_EQ(result->header.version, "HTTP/1.1");
}
