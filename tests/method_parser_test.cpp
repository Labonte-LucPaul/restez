#include <gtest/gtest.h>

#include <restez/http_methods.h>

#include "../src/request_parser/method_parser.h"

using restez::HttpMethod;
using restez::request_parser::deparseMethod;
using restez::request_parser::parseMethod;

class MethodParserSuite : public ::testing::Test {};

TEST_F(MethodParserSuite, ParseKnownMethods_ExpectEnumValues) {
  EXPECT_EQ(parseMethod("GET").value(), HttpMethod::GET);
  EXPECT_EQ(parseMethod("POST").value(), HttpMethod::POST);
  EXPECT_EQ(parseMethod("PUT").value(), HttpMethod::PUT);
  EXPECT_EQ(parseMethod("DELETE").value(), HttpMethod::DELETE);
  EXPECT_EQ(parseMethod("PATCH").value(), HttpMethod::PATCH);
  EXPECT_EQ(parseMethod("HEAD").value(), HttpMethod::HEAD);
  EXPECT_EQ(parseMethod("OPTIONS").value(), HttpMethod::OPTIONS);
  EXPECT_EQ(parseMethod("TRACE").value(), HttpMethod::TRACE);
  EXPECT_EQ(parseMethod("CONNECT").value(), HttpMethod::CONNECT);
}

TEST_F(MethodParserSuite, ParseQuery_ExpectInvalidMethod) {
  const auto result = parseMethod("QUERY");

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), "Invalid method 'QUERY'");
}

TEST_F(MethodParserSuite, ParseLowercaseMethod_ExpectInvalidMethod) {
  const auto result = parseMethod("get");

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), "Invalid method 'get'");
}

TEST_F(MethodParserSuite, ParseEmptyMethod_ExpectInvalidMethod) {
  const auto result = parseMethod("");

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), "Invalid method ''");
}

TEST_F(MethodParserSuite, DeparseKnownMethods_ExpectMethodNames) {
  EXPECT_EQ(deparseMethod(HttpMethod::GET).value(), "GET");
  EXPECT_EQ(deparseMethod(HttpMethod::POST).value(), "POST");
  EXPECT_EQ(deparseMethod(HttpMethod::PUT).value(), "PUT");
  EXPECT_EQ(deparseMethod(HttpMethod::DELETE).value(), "DELETE");
  EXPECT_EQ(deparseMethod(HttpMethod::PATCH).value(), "PATCH");
  EXPECT_EQ(deparseMethod(HttpMethod::HEAD).value(), "HEAD");
  EXPECT_EQ(deparseMethod(HttpMethod::OPTIONS).value(), "OPTIONS");
  EXPECT_EQ(deparseMethod(HttpMethod::TRACE).value(), "TRACE");
  EXPECT_EQ(deparseMethod(HttpMethod::CONNECT).value(), "CONNECT");
  EXPECT_EQ(deparseMethod(HttpMethod::QUERY).value(), "QUERY");
}

TEST_F(MethodParserSuite, DeparseInvalidEnumValue_ExpectError) {
  const auto result = deparseMethod(static_cast<HttpMethod>(std::numeric_limits<std::uint8_t>::max()));

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), std::format("Invalid method '{}'", std::numeric_limits<std::uint8_t>::max()));
}
