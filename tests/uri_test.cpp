//
// Created by luc on 2026-10-30.
//

#include <gtest/gtest.h>
#include <sstream>
#include <string>

#include "restez/url.hpp"

using std::operator""sv;

class urlTest : public ::testing::Test {};

TEST_F(urlTest, Geturl_ExpecturlString) {
  const auto url = restez::parseUrl("http://perdu.com");
  ASSERT_TRUE(url);
  EXPECT_EQ(url.value().absolute_url, "http://perdu.com");
}

TEST_F(urlTest, ValidateComparaisonOperators_ExpectNoFailure) {
  restez::Url url{.absolute_url = "/test"};
  EXPECT_EQ(url, url);
  EXPECT_NE(url, restez::Url{"/test2"});
  EXPECT_LT(url, restez::Url{"/test2"});
  EXPECT_GT(restez::Url{"/test2"}, url);
  EXPECT_LE(url, restez::Url{"/test2"});
  EXPECT_GE(restez::Url{"/test2"}, url);
  EXPECT_TRUE(url == restez::Url{"/test"});
  EXPECT_FALSE(url != restez::Url{"/test"});
  EXPECT_TRUE(url < restez::Url{"/test2"});
  EXPECT_FALSE(url > restez::Url{"/test2"});
  EXPECT_TRUE(restez::Url{"/test2"} > url);
  EXPECT_FALSE(restez::Url{"/test2"} < url);
  EXPECT_TRUE(url <= restez::Url{"/test2"});
  EXPECT_FALSE(url >= restez::Url{"/test2"});
  EXPECT_TRUE(url <= url);
  EXPECT_TRUE(url >= url);
}

TEST_F(urlTest, ValidateOutputStream_ExpectStringurl) {
  restez::Url url{"/test"};
  std::stringstream ss;
  ss << url;
  EXPECT_EQ(ss.str(), "/test");
}

TEST_F(urlTest, GetUrlScheme_ExpectURLScheme) {
  const auto url = restez::parseUrl("http://perdu.com");
  EXPECT_EQ(url->scheme, "http");
  const auto url2 = restez::parseUrl("https://perdu.com");
  EXPECT_EQ(url2->scheme, "https");
}

TEST_F(urlTest, GetUrlHost_ExpectURLHost) {
  const auto url = restez::parseUrl("https://perdu.com");
  EXPECT_EQ(url->host, "perdu.com"sv);
  const auto url2 = restez::parseUrl("http://www.perdu.com");
  EXPECT_EQ(url2->host, "www.perdu.com"sv);
  const auto url3 = restez::parseUrl("http://perdu.com:8080");
  EXPECT_EQ(url3->host, "perdu.com"sv);
}

TEST_F(urlTest, GetUrlPort_ExpectURLPort) {
  const auto url = restez::parseUrl("https://perdu.com:8080");
  EXPECT_EQ(url->port, 8080);
  const auto url2 = restez::parseUrl("http://perdu.com");
  EXPECT_EQ(url2->port, 80);
  const auto url3 = restez::parseUrl("http://perdu.com:80");
  EXPECT_EQ(url3->port, 80);
  const auto url4 = restez::parseUrl("https://perdu.com");
  EXPECT_EQ(url4->port, 443);
  const auto url5 = restez::parseUrl("https://perdu.com:8443");
  EXPECT_EQ(url5->port, 8443);
}

TEST_F(urlTest, GetResourcePath_ExpectResourcePathString) {
  const auto url = restez::parseUrl("https://perdu.com/resource/magic/path");
  EXPECT_EQ(url->path, "/resource/magic/path");
  const auto url2 = restez::parseUrl("http://perdu.com:8080/resource/magic/path");
  EXPECT_EQ(url2->path, "/resource/magic/path");
}

TEST_F(urlTest, GetResourcePathSplitted_ExpectResourcePathSplitted) {
  const auto url = restez::parseUrl("https://perdu.com/resource/magic/path");
  const auto& v = url->path_splitted;
  ASSERT_EQ(v.size(), 3);
  EXPECT_EQ(v[0], "resource");
  EXPECT_EQ(v[1], "magic");
  EXPECT_EQ(v[2], "path");
}

TEST_F(urlTest, GetQuery_ExpectQuery) {
  const auto url = restez::parseUrl("https://perdu.com/resource/magic/path?val1=3&val2=asdf#goto");
  const auto query = url->query;
  ASSERT_EQ(query.size(), 2);
  EXPECT_EQ(query[0].key, "val1");
  EXPECT_EQ(query[0].value, "3");
  EXPECT_EQ(query[1].key, "val2");
  EXPECT_EQ(query[1].value, "asdf");
}

TEST_F(urlTest, GetAnchor_ExpectAnchor) {
  const auto url = restez::parseUrl("https://perdu.com/resource/magic/path?val1=3&val2=asdf#goto");
  EXPECT_EQ(url->anchor, "goto");
}

TEST_F(urlTest, ParseUrlEmptyAnchor_ExpectInvalidAnchor) {
  const auto url = restez::parseUrl("https://perdu.com/resource/magic/path?val1=3&val2=asdf#");
  ASSERT_FALSE(url);
  EXPECT_EQ(url.error(), restez::UrlError::INVALID_ANCHOR);
}
