//
// Created by luc on 2026-11-25.
//

#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "../src/request_parser/extract_content_length.hpp"

using restez::request_parser::BodyLengthError;
using restez::request_parser::DEFAULT_CONTENT_SIZE;
using restez::request_parser::extractContentLength;

constexpr auto HTTP_GET_NO_CONTENT_LENGTH{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Type: application/json\r\nContent-Length: 345\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_LOWERCASE{"POST / HTTP/1.1\r\nHost: perdu.com\r\ncontent-length: 42\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_MIXED_CASE{"POST / HTTP/1.1\r\nHost: perdu.com\r\ncOnTeNt-LeNgTh: 17\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_NO_SPACE{"POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length:128\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_SURROUNDING_WHITESPACE{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: \t 256 \t \r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_ZERO{"POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 0\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_FIRST_HEADER{
  "POST / HTTP/1.1\r\nContent-Length: 12\r\nHost: perdu.com\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_WITH_BODY{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 18\r\n\r\n{\"data\": \"ABC123\"}"};
constexpr auto HTTP_POST_CONTENT_LENGTH_EMPTY{"POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length:\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_WHITESPACE_ONLY{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length:  \t \r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_NOT_A_NUMBER{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: abc\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_TRAILING_GARBAGE{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 12abc\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_NEGATIVE{"POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: -5\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_PLUS_SIGN{"POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: +5\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_MULTIPLE_VALUES{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 10, 10\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_INNER_SPACE{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 1 0\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_OVERFLOW{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 999999999999999999999999999999\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_TOO_LARGE{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 10485761\r\n\r\n"};
constexpr auto HTTP_POST_CONTENT_LENGTH_AT_DEFAULT_LIMIT{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 10485760\r\n\r\n"};
constexpr auto HTTP_POST_SIMILAR_HEADER_NAME{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nX-Content-Length: 99\r\nContent-Lengths: 77\r\n\r\n"};
constexpr auto HTTP_POST_HEADER_WITHOUT_COLON{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nMalformedHeaderLine\r\nContent-Length: 64\r\n\r\n"};
constexpr auto HTTP_POST_DUPLICATED_CONTENT_LENGTH{
  "POST / HTTP/1.1\r\nHost: perdu.com\r\nContent-Length: 5\r\nContent-Length: 9\r\n\r\n"};
constexpr auto HTTP_START_LINE_LOOKS_LIKE_HEADER{"Content-Length: 50\r\nHost: perdu.com\r\n\r\n"};

class ExtractContentLengthSuite : public ::testing::Test {};

TEST_F(ExtractContentLengthSuite, NoContentLengthHeader_ExpectZero) {
  const auto result = extractContentLength(HTTP_GET_NO_CONTENT_LENGTH);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 0);
}

TEST_F(ExtractContentLengthSuite, EmptyChunk_ExpectZero) {
  const auto result = extractContentLength("");
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 0);
}

TEST_F(ExtractContentLengthSuite, StartLineOnly_ExpectZero) {
  const auto result = extractContentLength("POST / HTTP/1.1\r\n\r\n");
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 0);
}

TEST_F(ExtractContentLengthSuite, ValidContentLength_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 345);
}

TEST_F(ExtractContentLengthSuite, LowercaseHeaderName_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_LOWERCASE);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 42);
}

TEST_F(ExtractContentLengthSuite, MixedCaseHeaderName_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_MIXED_CASE);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 17);
}

TEST_F(ExtractContentLengthSuite, NoSpaceAfterColon_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_NO_SPACE);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 128);
}

TEST_F(ExtractContentLengthSuite, SurroundingSpacesAndTabs_ExpectTrimmedValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_SURROUNDING_WHITESPACE);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 256);
}

TEST_F(ExtractContentLengthSuite, ZeroContentLength_ExpectZero) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_ZERO);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 0);
}

TEST_F(ExtractContentLengthSuite, ContentLengthIsFirstHeader_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_FIRST_HEADER);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 12);
}

TEST_F(ExtractContentLengthSuite, ChunkContainsBody_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_WITH_BODY);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 18);
}

TEST_F(ExtractContentLengthSuite, EmptyValue_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_EMPTY);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, WhitespaceOnlyValue_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_WHITESPACE_ONLY);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, NonNumericValue_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_NOT_A_NUMBER);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, TrailingGarbage_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_TRAILING_GARBAGE);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, NegativeValue_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_NEGATIVE);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, PlusSignValue_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_PLUS_SIGN);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, CommaSeparatedValues_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_MULTIPLE_VALUES);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, InnerWhitespace_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_INNER_SPACE);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, ValueOverflowsSizeT_ExpectInvalidHeader) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_OVERFLOW);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::INVALID_HEADER);
}

TEST_F(ExtractContentLengthSuite, ValueAboveDefaultLimit_ExpectPayloadTooLarge) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_TOO_LARGE);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::PAYLOAD_TOO_LARGE);
}

TEST_F(ExtractContentLengthSuite, ValueEqualsDefaultLimit_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_AT_DEFAULT_LIMIT);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, DEFAULT_CONTENT_SIZE);
}

TEST_F(ExtractContentLengthSuite, ValueAboveCustomLimit_ExpectPayloadTooLarge) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH, 344);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error(), BodyLengthError::PAYLOAD_TOO_LARGE);
}

TEST_F(ExtractContentLengthSuite, ValueEqualsCustomLimit_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH, 345);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 345);
}

TEST_F(ExtractContentLengthSuite, CustomLimitAboveDefault_ExpectValue) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_TOO_LARGE, DEFAULT_CONTENT_SIZE * 2);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, DEFAULT_CONTENT_SIZE + 1);
}

TEST_F(ExtractContentLengthSuite, ZeroLimitWithZeroLength_ExpectZero) {
  const auto result = extractContentLength(HTTP_POST_CONTENT_LENGTH_ZERO, 0);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 0);
}

TEST_F(ExtractContentLengthSuite, SimilarHeaderNames_ExpectIgnoredAndZero) {
  const auto result = extractContentLength(HTTP_POST_SIMILAR_HEADER_NAME);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 0);
}

TEST_F(ExtractContentLengthSuite, LineWithoutColon_ExpectSkippedAndValueFound) {
  const auto result = extractContentLength(HTTP_POST_HEADER_WITHOUT_COLON);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 64);
}

TEST_F(ExtractContentLengthSuite, DuplicatedContentLength_ExpectFirstValue) {
  const auto result = extractContentLength(HTTP_POST_DUPLICATED_CONTENT_LENGTH);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 5);
}

TEST_F(ExtractContentLengthSuite, StartLineIsSkipped_ExpectZero) {
  const auto result = extractContentLength(HTTP_START_LINE_LOOKS_LIKE_HEADER);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 0);
}

TEST_F(ExtractContentLengthSuite, NonNullTerminatedView_ExpectParsedWithinBounds) {
  const std::string buffer{"POST / HTTP/1.1\r\nContent-Length: 12345"};
  // View stops before the last two digits: the parser must not read past the view.
  const std::string_view chunk{buffer.data(), buffer.size() - 2};
  const auto result = extractContentLength(chunk);
  ASSERT_TRUE(result);
  EXPECT_EQ(*result, 123);
}
