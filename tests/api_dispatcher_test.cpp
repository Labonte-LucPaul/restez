//
// Created by luc on 2026-11-17.
//

#include <gtest/gtest.h>

#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../src/api/api_dispatcher.hpp"

#include "restez/http_methods.h"
#include "restez/http_request.h"
#include "restez/http_response.hpp"
#include "restez/http_status_codes.h"

using std::operator""sv;

class ApiDispatcherSuite : public ::testing::Test {
 protected:
  static restez::HttpRequest makeRequest(
    const restez::HttpMethod method, const std::string& path,
    std::map<std::string, std::vector<std::string>, std::less<>> request_metadata = {}) {
    const restez::Url url{.absolute_url = path,
                          .scheme = "http",
                          .host = "perdu.com",
                          .port = 80,
                          .path = path,
                          .path_splitted = {},
                          .query = {},
                          .anchor = {}};
    return restez::HttpRequest{.header = restez::HttpHeader{.method = method,
                                                            .url = url,
                                                            .version = "HTTP/1.1",
                                                            .host = "perdu.com",
                                                            .port = 80,
                                                            .user_agent = "restez-test",
                                                            .accept = {"*/*"}},
                               .body = restez::HttpBody{.request_metadata = std::move(request_metadata), .body = {}}};
  }

  static restez::HttpResponse makeResponse(const restez::HttpStatusCodes status_code, std::string body) {
    return restez::HttpResponse{
      .status_code = status_code, .content_type = "text/plain", .headers = {}, .body = std::move(body)};
  }
};

TEST_F(ApiDispatcherSuite, DispatchRegisteredGet_ExpectCallbackResponse) {
  restez::api::ApiDispatcher dispatcher;
  const auto* expected_request = static_cast<const restez::HttpRequest*>(nullptr);

  const auto& returned_dispatcher =
    dispatcher.registerGet("/health", [&expected_request](const restez::HttpRequest& request) {
      expected_request = &request;
      return makeResponse(restez::HttpStatusCodes::OK, "get ok");
    });

  const auto request = makeRequest(restez::HttpMethod::GET, "/health");
  const auto response = dispatcher.dispatch(request);

  EXPECT_EQ(&returned_dispatcher, &dispatcher);
  EXPECT_NE(&expected_request, nullptr);
  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::OK);
  EXPECT_EQ(response.content_type, "text/plain");
  EXPECT_EQ(response.body, "get ok");
}

TEST_F(ApiDispatcherSuite, DispatchRegisteredMethods_ExpectMatchingMethodCallback) {
  restez::api::ApiDispatcher dispatcher;
  dispatcher
    .registerGet("/resource",
                 [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "get"); })
    .registerPost("/resource",
                  [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::CREATED, "post"); })
    .registerPut("/resource",
                 [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::ACCEPTED, "put"); })
    .registerDelete(
      "/resource",
      [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::NO_CONTENT, "delete"); })
    .registerPatch(
      "/resource",
      [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::PARTIAL_CONTENT, "patch"); })
    .registerQuery("/resource",
                   [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "query"); });

  const auto get_response = dispatcher.dispatch(makeRequest(restez::HttpMethod::GET, "/resource"));
  const auto post_response = dispatcher.dispatch(makeRequest(restez::HttpMethod::POST, "/resource"));
  const auto put_response = dispatcher.dispatch(makeRequest(restez::HttpMethod::PUT, "/resource"));
  const auto delete_response = dispatcher.dispatch(makeRequest(restez::HttpMethod::DELETE, "/resource"));
  const auto patch_response = dispatcher.dispatch(makeRequest(restez::HttpMethod::PATCH, "/resource"));
  const auto query_response = dispatcher.dispatch(makeRequest(restez::HttpMethod::QUERY, "/resource"));

  EXPECT_EQ(get_response.body, "get");
  EXPECT_EQ(post_response.body, "post");
  EXPECT_EQ(put_response.body, "put");
  EXPECT_EQ(delete_response.body, "delete");
  EXPECT_EQ(patch_response.body, "patch");
  EXPECT_EQ(query_response.body, "query");
  EXPECT_EQ(post_response.status_code, restez::HttpStatusCodes::CREATED);
  EXPECT_EQ(delete_response.status_code, restez::HttpStatusCodes::NO_CONTENT);
}

TEST_F(ApiDispatcherSuite, RegisterSameMethodAndUriTwice_ExpectException) {
  restez::api::ApiDispatcher dispatcher;

  dispatcher.registerGet("/replace",
                         [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "first"); });

  EXPECT_THROW(
    dispatcher.registerGet(
      "/replace", [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::ACCEPTED, "second"); }),
    std::logic_error);

  const auto response = dispatcher.dispatch(makeRequest(restez::HttpMethod::GET, "/replace"));
}

TEST_F(ApiDispatcherSuite, DispatchUnknownRoute_ExpectNotFoundTextResponse) {
  const restez::api::ApiDispatcher dispatcher;

  const auto response = dispatcher.dispatch(makeRequest(restez::HttpMethod::GET, "/missing"));

  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::NOT_FOUND);
  EXPECT_EQ(response.content_type, "text/plain");
  EXPECT_EQ(response.body, "Not Found");
}

TEST_F(ApiDispatcherSuite, DispatchUnknownRouteWithJsonContentType_ExpectNotFoundJsonResponse) {
  const restez::api::ApiDispatcher dispatcher;
  const auto request =
    makeRequest(restez::HttpMethod::GET, "/missing", {{"content-type", {"application/json; charset=utf-8"}}});

  const auto response = dispatcher.dispatch(request);

  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::NOT_FOUND);
  EXPECT_EQ(response.content_type, "application/json");
  EXPECT_EQ(response.body, R"({"error":"Not Found"})");
}

TEST_F(ApiDispatcherSuite, DispatchUnsupportedMethod_ExpectMethodNotAllowedTextResponse) {
  restez::api::ApiDispatcher dispatcher;
  dispatcher.registerGet("/resource",
                         [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "get"); });

  const auto response = dispatcher.dispatch(makeRequest(restez::HttpMethod::HEAD, "/resource"));

  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::METHOD_NOT_ALLOWED);
  EXPECT_EQ(response.content_type, "text/plain");
  EXPECT_EQ(response.body, "Method Not Allowed");
}

TEST_F(ApiDispatcherSuite, TransparentStringHash_ExpectEqualHashForEquivalentStringViews) {
  const restez::TransparentStringHash hash;
  const std::string route{"/resource"};
  const std::string_view route_view{route};

  EXPECT_EQ(hash(route), hash(route_view));
  EXPECT_EQ(hash(route_view), hash("/resource"sv));
}

TEST_F(ApiDispatcherSuite, DispatchWithEmptyContentTypeHeader_ExpectNotFoundTextResponseWithoutCrash) {
  const restez::api::ApiDispatcher dispatcher;
  const auto request = makeRequest(restez::HttpMethod::GET, "/missing", {{"content-type", {}}});

  const auto response = dispatcher.dispatch(request);

  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::NOT_FOUND);
  EXPECT_EQ(response.content_type, "text/plain");
  EXPECT_EQ(response.body, "Not Found");
}

TEST_F(ApiDispatcherSuite, DispatchThrowingCallback_ExpectInternalServerErrorResponse) {
  restez::api::ApiDispatcher dispatcher;
  dispatcher.registerGet(
    "/throws", [](const restez::HttpRequest&) -> restez::HttpResponse { throw std::runtime_error("handler failure"); });

  const auto request = makeRequest(restez::HttpMethod::GET, "/throws");

  EXPECT_NO_THROW({
    const auto response = dispatcher.dispatch(request);
    EXPECT_EQ(response.status_code, restez::HttpStatusCodes::INTERNAL_SERVER_ERROR);
    // The exception message must not be leaked to the client.
    EXPECT_EQ(response.body, "Internal Server Error");
  });
}

TEST_F(ApiDispatcherSuite, RegisterNullCallback_ExpectInvalidArgument) {
  restez::api::ApiDispatcher dispatcher;

  EXPECT_THROW(dispatcher.registerGet("/null", nullptr), std::invalid_argument);
  EXPECT_THROW(dispatcher.registerPost("/null", restez::ApiDispatcherCallback_t{}), std::invalid_argument);
}

TEST_F(ApiDispatcherSuite, DispatchCallbackThrowingNonStdException_ExpectInternalServerErrorResponse) {
  restez::api::ApiDispatcher dispatcher;
  dispatcher.registerGet("/throws", [](const restez::HttpRequest&) -> restez::HttpResponse { throw 42; });

  const auto request = makeRequest(restez::HttpMethod::GET, "/throws");

  EXPECT_NO_THROW({
    const auto response = dispatcher.dispatch(request);
    EXPECT_EQ(response.status_code, restez::HttpStatusCodes::INTERNAL_SERVER_ERROR);
  });
}

TEST_F(ApiDispatcherSuite, DispatchUnregisteredMethodOnUnknownRoute_ExpectNotFound) {
  restez::api::ApiDispatcher dispatcher;
  dispatcher.registerGet("/resource",
                         [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "get"); });

  const auto response = dispatcher.dispatch(makeRequest(restez::HttpMethod::HEAD, "/other"));

  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::NOT_FOUND);
  EXPECT_FALSE(response.headers.contains("Allow"));
}

TEST_F(ApiDispatcherSuite, DispatchUnregisteredMethod_ExpectAllowHeaderListingRegisteredMethods) {
  restez::api::ApiDispatcher dispatcher;
  dispatcher
    .registerGet("/resource",
                 [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "get"); })
    .registerPost("/resource",
                  [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::CREATED, "post"); });

  const auto response = dispatcher.dispatch(makeRequest(restez::HttpMethod::DELETE, "/resource"));

  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::METHOD_NOT_ALLOWED);
  ASSERT_TRUE(response.headers.contains("Allow"));
  EXPECT_EQ(response.headers.at("Allow"), "GET, POST");
}

TEST_F(ApiDispatcherSuite, RegisterSameMethodTwice_ExpectAllowHeaderWithoutDuplicates) {
  restez::api::ApiDispatcher dispatcher;
  dispatcher.registerGet("/resource",
                         [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "first"); });

  EXPECT_THROW(
    dispatcher.registerGet(
      "/resource", [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "second"); }),
    std::logic_error);

  const auto response = dispatcher.dispatch(makeRequest(restez::HttpMethod::POST, "/resource"));

  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::METHOD_NOT_ALLOWED);
  ASSERT_TRUE(response.headers.contains("Allow"));
  EXPECT_EQ(response.headers.at("Allow"), "GET");
}

TEST_F(ApiDispatcherSuite, RegisterNullCallback_ExpectMethodNotAddedToAllowHeader) {
  restez::api::ApiDispatcher dispatcher;
  dispatcher.registerGet("/resource",
                         [](const restez::HttpRequest&) { return makeResponse(restez::HttpStatusCodes::OK, "get"); });
  EXPECT_THROW(dispatcher.registerPost("/resource", nullptr), std::invalid_argument);

  const auto response = dispatcher.dispatch(makeRequest(restez::HttpMethod::POST, "/resource"));

  EXPECT_EQ(response.status_code, restez::HttpStatusCodes::METHOD_NOT_ALLOWED);
  ASSERT_TRUE(response.headers.contains("Allow"));
  EXPECT_EQ(response.headers.at("Allow"), "GET");
}

// TEST_F(ApiDispatcherSuite, MoveConstructDispatcher_ExpectRoutesDispatchedByNewInstance) {
//   restez::api::ApiDispatcher source;
//   source.registerGet("/health", [](const restez::HttpRequest&) {
//     return makeResponse(restez::HttpStatusCodes::OK, "moved");
//   });
//
//   // methods_ stores references to the member maps; after a move they must refer to the new instance's maps.
//   const restez::api::ApiDispatcher moved{std::move(source)};
//   const auto response = moved.dispatch(makeRequest(restez::HttpMethod::GET, "/health"));
//
//   EXPECT_EQ(response.status_code, restez::HttpStatusCodes::OK);
//   EXPECT_EQ(response.body, "moved");
// }
