//
// Created by luc on 2026-11-26.
//

#include <gtest/gtest.h>

#include "../src/request_parser/keep_alive.hpp"

using restez::request_parser::keepAlive;

constexpr auto HTTP11_NO_CONNECTION{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTTP10_NO_CONNECTION{
  "GET / HTTP/1.0\r\nHost: perdu.com\r\nUser-Agent: curl/8.14.1\r\nAccept: */*\r\n\r\n"};
constexpr auto HTTP11_CONNECTION_CLOSE{"GET / HTTP/1.1\r\nHost: perdu.com\r\nConnection: close\r\n\r\n"};
constexpr auto HTTP11_CONNECTION_CLOSE_MIXED_CASE{"GET / HTTP/1.1\r\nHost: perdu.com\r\nConnection: ClOsE\r\n\r\n"};
constexpr auto HTTP11_CONNECTION_KEEP_ALIVE{"GET / HTTP/1.1\r\nHost: perdu.com\r\nConnection: keep-alive\r\n\r\n"};
constexpr auto HTTP10_CONNECTION_CLOSE{"GET / HTTP/1.0\r\nHost: perdu.com\r\nConnection: close\r\n\r\n"};
constexpr auto HTTP10_CONNECTION_KEEP_ALIVE{"GET / HTTP/1.0\r\nHost: perdu.com\r\nConnection: keep-alive\r\n\r\n"};
constexpr auto HTTP10_CONNECTION_KEEP_ALIVE_MIXED_CASE{
  "GET / HTTP/1.0\r\nHost: perdu.com\r\nConnection: Keep-Alive\r\n\r\n"};
constexpr auto HTTP11_LOWERCASE_HEADER_NAME_CLOSE{"GET / HTTP/1.1\r\nHost: perdu.com\r\nconnection: close\r\n\r\n"};
constexpr auto HTTP10_UPPERCASE_HEADER_NAME_KEEP_ALIVE{
  "GET / HTTP/1.0\r\nHost: perdu.com\r\nCONNECTION: keep-alive\r\n\r\n"};
constexpr auto HTTP11_CONNECTION_CLOSE_WHITESPACE{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nConnection: \t close \t\r\n\r\n"};
constexpr auto HTTP10_CONNECTION_KEEP_ALIVE_NO_SPACE{
  "GET / HTTP/1.0\r\nHost: perdu.com\r\nConnection:keep-alive\r\n\r\n"};
constexpr auto HTTP11_CONNECTION_UNKNOWN_TOKEN{"GET / HTTP/1.1\r\nHost: perdu.com\r\nConnection: upgrade\r\n\r\n"};
constexpr auto HTTP10_CONNECTION_UNKNOWN_TOKEN{"GET / HTTP/1.0\r\nHost: perdu.com\r\nConnection: upgrade\r\n\r\n"};
constexpr auto HTTP11_CONNECTION_EMPTY{"GET / HTTP/1.1\r\nHost: perdu.com\r\nConnection:\r\n\r\n"};
constexpr auto HTTP10_CONNECTION_EMPTY{"GET / HTTP/1.0\r\nHost: perdu.com\r\nConnection:\r\n\r\n"};
constexpr auto HTTP11_CONNECTION_LIST_WITH_CLOSE{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nConnection: Upgrade, close\r\n\r\n"};
constexpr auto HTTP10_CONNECTION_LIST_WITH_KEEP_ALIVE{
  "GET / HTTP/1.0\r\nHost: perdu.com\r\nConnection: keep-alive, Upgrade\r\n\r\n"};
constexpr auto HTTP11_SIMILAR_HEADER_NAME{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nX-Connection: close\r\nProxy-Connection: close\r\n\r\n"};
constexpr auto HTTP10_SIMILAR_HEADER_NAME{"GET / HTTP/1.0\r\nHost: perdu.com\r\nX-Connection: keep-alive\r\n\r\n"};
constexpr auto HTTP11_VERSION_STRING_IN_HEADER_VALUE{
  "GET / HTTP/1.1\r\nHost: perdu.com\r\nUser-Agent: legacy-client HTTP/1.0\r\n\r\n"};
constexpr auto HTTP10_VERSION_STRING_IN_HEADER_VALUE{
  "GET / HTTP/1.0\r\nHost: perdu.com\r\nUser-Agent: modern-client HTTP/1.1\r\n\r\n"};
constexpr auto HTTP11_POST_CONNECTION_CLOSE{
  "POST /api/users HTTP/1.1\r\nHost: perdu.com\r\nContent-Type: application/json\r\nContent-Length: 18\r\nConnection: "
  "close\r\n\r\n"};
constexpr auto HTTP11_CONNECTION_FIRST_HEADER_CLOSE{"GET / HTTP/1.1\r\nConnection: close\r\nHost: perdu.com\r\n\r\n"};

class KeepAliveSuite : public ::testing::Test {};

// --- Defaults depending on the protocol version ---

TEST_F(KeepAliveSuite, Http11WithoutConnectionHeader_ExpectKeepAlive) { EXPECT_TRUE(keepAlive(HTTP11_NO_CONNECTION)); }

TEST_F(KeepAliveSuite, Http10WithoutConnectionHeader_ExpectClose) { EXPECT_FALSE(keepAlive(HTTP10_NO_CONNECTION)); }

TEST_F(KeepAliveSuite, Http11VersionStringInHeaderValue_ExpectKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP11_VERSION_STRING_IN_HEADER_VALUE));
}

TEST_F(KeepAliveSuite, Http10VersionStringInHeaderValue_ExpectClose) {
  EXPECT_FALSE(keepAlive(HTTP10_VERSION_STRING_IN_HEADER_VALUE));
}

// --- Explicit "close" ---

TEST_F(KeepAliveSuite, Http11ConnectionClose_ExpectClose) { EXPECT_FALSE(keepAlive(HTTP11_CONNECTION_CLOSE)); }

TEST_F(KeepAliveSuite, Http10ConnectionClose_ExpectClose) { EXPECT_FALSE(keepAlive(HTTP10_CONNECTION_CLOSE)); }

TEST_F(KeepAliveSuite, ConnectionCloseMixedCaseValue_ExpectClose) {
  EXPECT_FALSE(keepAlive(HTTP11_CONNECTION_CLOSE_MIXED_CASE));
}

TEST_F(KeepAliveSuite, LowercaseHeaderNameClose_ExpectClose) {
  EXPECT_FALSE(keepAlive(HTTP11_LOWERCASE_HEADER_NAME_CLOSE));
}

TEST_F(KeepAliveSuite, ConnectionCloseSurroundedByWhitespace_ExpectClose) {
  EXPECT_FALSE(keepAlive(HTTP11_CONNECTION_CLOSE_WHITESPACE));
}

TEST_F(KeepAliveSuite, PostRequestConnectionClose_ExpectClose) {
  EXPECT_FALSE(keepAlive(HTTP11_POST_CONNECTION_CLOSE));
}

TEST_F(KeepAliveSuite, ConnectionCloseIsFirstHeader_ExpectClose) {
  EXPECT_FALSE(keepAlive(HTTP11_CONNECTION_FIRST_HEADER_CLOSE));
}

// --- Explicit "keep-alive" ---

TEST_F(KeepAliveSuite, Http11ConnectionKeepAlive_ExpectKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP11_CONNECTION_KEEP_ALIVE));
}

TEST_F(KeepAliveSuite, Http10ConnectionKeepAlive_ExpectKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP10_CONNECTION_KEEP_ALIVE));
}

TEST_F(KeepAliveSuite, Http10ConnectionKeepAliveMixedCase_ExpectKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP10_CONNECTION_KEEP_ALIVE_MIXED_CASE));
}

TEST_F(KeepAliveSuite, UppercaseHeaderNameKeepAlive_ExpectKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP10_UPPERCASE_HEADER_NAME_KEEP_ALIVE));
}

TEST_F(KeepAliveSuite, Http10ConnectionKeepAliveNoSpace_ExpectKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP10_CONNECTION_KEEP_ALIVE_NO_SPACE));
}

// --- Unknown / empty Connection values fall back to the version default ---

TEST_F(KeepAliveSuite, Http11UnknownConnectionToken_ExpectKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP11_CONNECTION_UNKNOWN_TOKEN));
}

TEST_F(KeepAliveSuite, Http10UnknownConnectionToken_ExpectClose) {
  EXPECT_FALSE(keepAlive(HTTP10_CONNECTION_UNKNOWN_TOKEN));
}

TEST_F(KeepAliveSuite, Http11EmptyConnectionValue_ExpectKeepAlive) { EXPECT_TRUE(keepAlive(HTTP11_CONNECTION_EMPTY)); }

TEST_F(KeepAliveSuite, Http10EmptyConnectionValue_ExpectClose) { EXPECT_FALSE(keepAlive(HTTP10_CONNECTION_EMPTY)); }

// --- Similar header names must be ignored ---

TEST_F(KeepAliveSuite, Http11SimilarHeaderNames_ExpectIgnoredAndKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP11_SIMILAR_HEADER_NAME));
}

TEST_F(KeepAliveSuite, Http10SimilarHeaderNames_ExpectIgnoredAndClose) {
  EXPECT_FALSE(keepAlive(HTTP10_SIMILAR_HEADER_NAME));
}

// --- Connection is a comma-separated list of options (RFC 9110 §7.6.1) ---

TEST_F(KeepAliveSuite, Http11ConnectionListContainingClose_ExpectClose) {
  EXPECT_FALSE(keepAlive(HTTP11_CONNECTION_LIST_WITH_CLOSE));
}

TEST_F(KeepAliveSuite, Http10ConnectionListContainingKeepAlive_ExpectKeepAlive) {
  EXPECT_TRUE(keepAlive(HTTP10_CONNECTION_LIST_WITH_KEEP_ALIVE));
}
