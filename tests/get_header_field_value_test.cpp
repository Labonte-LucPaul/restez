#include <gtest/gtest.h>

#include "../src/request_parser/get_header_field_value.hpp"

using restez::request_parser::getHeaderFieldValue;

class GetHeaderFieldValueSuite : public ::testing::Test {};

TEST_F(GetHeaderFieldValueSuite, ExistingHeader_ExpectValue) {
  constexpr std::string_view request{
    "GET / HTTP/1.1\r\nHost: example.com\r\nContent-Type: application/json\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Content-Type");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "application/json");
}

TEST_F(GetHeaderFieldValueSuite, HeaderNameIsCaseInsensitive_ExpectValue) {
  constexpr std::string_view request{"GET / HTTP/1.1\r\nhOsT: example.com\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Host");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "example.com");
}

TEST_F(GetHeaderFieldValueSuite, ValueHasSurroundingSpacesAndTabs_ExpectTrimmedValue) {
  constexpr std::string_view request{"GET / HTTP/1.1\r\nConnection: \t keep-alive \t\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Connection");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "keep-alive");
}

TEST_F(GetHeaderFieldValueSuite, HeaderWithoutSpaceAfterColon_ExpectValue) {
  constexpr std::string_view request{"GET / HTTP/1.1\r\nContent-Length:42\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Content-Length");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "42");
}

TEST_F(GetHeaderFieldValueSuite, EmptyHeaderValue_ExpectNullopt) {
  constexpr std::string_view request{"GET / HTTP/1.1\r\nConnection:\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Connection");

  EXPECT_FALSE(result.has_value());
}

TEST_F(GetHeaderFieldValueSuite, WhitespaceOnlyHeaderValue_ExpectNullopt) {
  constexpr std::string_view request{"GET / HTTP/1.1\r\nConnection: \t \r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Connection");

  EXPECT_FALSE(result.has_value());
}

TEST_F(GetHeaderFieldValueSuite, MissingHeader_ExpectEmptyString) {
  constexpr std::string_view request{"GET / HTTP/1.1\r\nHost: example.com\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Connection");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "");
}

TEST_F(GetHeaderFieldValueSuite, SimilarHeaderNamesAreIgnored_ExpectEmptyString) {
  constexpr std::string_view request{
    "GET / HTTP/1.1\r\nX-Connection: close\r\nProxy-Connection: close\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Connection");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "");
}

TEST_F(GetHeaderFieldValueSuite, MalformedHeaderLineIsSkipped_ExpectLaterValue) {
  constexpr std::string_view request{
    "GET / HTTP/1.1\r\nMalformedHeaderLine\r\nContent-Length: 64\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Content-Length");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "64");
}

TEST_F(GetHeaderFieldValueSuite, StartLineLooksLikeHeader_ExpectSkipped) {
  constexpr std::string_view request{"Content-Length: 50\r\nHost: example.com\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Content-Length");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "");
}

TEST_F(GetHeaderFieldValueSuite, DuplicateHeaders_ExpectFirstValue) {
  constexpr std::string_view request{
    "GET / HTTP/1.1\r\nAccept: text/plain\r\nAccept: application/json\r\n\r\n"};

  const auto result = getHeaderFieldValue(request, "Accept");

  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, "text/plain");
}
