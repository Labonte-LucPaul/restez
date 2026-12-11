#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include "../src/utility/string_manip.h"

using restez::utility::asBytes;
using restez::utility::asStringView;
using restez::utility::split;
using restez::utility::splitHalf;
using restez::utility::toLower;
using restez::utility::trim;
using restez::utility::urlDecode;

class StringManipSuite : public ::testing::Test {};

TEST_F(StringManipSuite, TrimSurroundingWhitespace_ExpectTrimmedView) {
  EXPECT_EQ(trim(" \t\r\n hello world \n\t "), "hello world");
}

TEST_F(StringManipSuite, TrimWhitespaceOnly_ExpectEmptyView) {
  EXPECT_TRUE(trim(" \t\r\n ").empty());
}

TEST_F(StringManipSuite, TrimNoWhitespace_ExpectSameText) {
  EXPECT_EQ(trim("hello"), "hello");
}

TEST_F(StringManipSuite, ToLowerMixedCase_ExpectLowercaseString) {
  EXPECT_EQ(toLower("HeLLo-123"), "hello-123");
}

TEST_F(StringManipSuite, SplitHalfWithDelimiter_ExpectFirstTwoParts) {
  const auto [first, second] = splitHalf("alpha:beta:gamma", ":");

  EXPECT_EQ(first, "alpha");
  EXPECT_EQ(second, "beta");
}

TEST_F(StringManipSuite, SplitHalfWithoutDelimiter_ExpectOnlyFirstPart) {
  const auto [first, second] = splitHalf("alpha", ":");

  EXPECT_EQ(first, "alpha");
  EXPECT_EQ(second, "");
}

TEST_F(StringManipSuite, SplitCommaSeparatedValues_ExpectTrimmedParts) {
  const auto result = split(" alpha, beta ,gamma ", ",");

  ASSERT_EQ(result.size(), 3);
  EXPECT_EQ(result[0], "alpha");
  EXPECT_EQ(result[1], "beta");
  EXPECT_EQ(result[2], "gamma");
}

TEST_F(StringManipSuite, SplitEmptyString_ExpectOneEmptyPart) {
  const auto result = split("", ",");

  ASSERT_EQ(result.size(), 1);
  EXPECT_EQ(result[0], "");
}

TEST_F(StringManipSuite, AsBytesAndAsStringView_ExpectRoundTrip) {
  constexpr std::string_view text{"hello"};

  const auto bytes = asBytes(text);
  const auto view = asStringView(bytes);

  EXPECT_EQ(view, text);
}

TEST_F(StringManipSuite, UrlDecodePercentEncodedAscii_ExpectDecodedString) {
  EXPECT_EQ(urlDecode("hello%20world%21", false), "hello world!");
}

TEST_F(StringManipSuite, UrlDecodePlusAsSpaceEnabled_ExpectSpaces) {
  EXPECT_EQ(urlDecode("hello+world", true), "hello world");
}

TEST_F(StringManipSuite, UrlDecodePlusAsSpaceDisabled_ExpectPlusPreserved) {
  EXPECT_EQ(urlDecode("hello+world", false), "hello+world");
}

TEST_F(StringManipSuite, UrlDecodeInvalidPercentSequence_ExpectOriginalPercentTextPreserved) {
  EXPECT_EQ(urlDecode("abc%ZZdef", false), "abc%ZZdef");
}

TEST_F(StringManipSuite, UrlDecodeIncompletePercentSequence_ExpectOriginalPercentTextPreserved) {
  EXPECT_EQ(urlDecode("abc%2", false), "abc%2");
}

TEST_F(StringManipSuite, UrlDecodeNonAsciiByte_ExpectOriginalPercentTextPreserved) {
  EXPECT_EQ(urlDecode("%FF", false), "%FF");
}
