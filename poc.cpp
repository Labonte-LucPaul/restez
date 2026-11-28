#include <iostream>
#include "../../home/luc/projects/restez/src/request_parser/parse_http.hpp"
#include "restez/api_dispatcher.hpp"
#include "restez/http_request.h"
#include "restez/http_response.hpp"
int main(int argc, char** argv) {
  std::string raw = argc > 1 && std::string(argv[1]) == "q"
                      ? "GET /?a&&b HTTP/1.1\r\nHost: x\r\n\r\n"
                      : "GET /missing HTTP/1.1\r\nHost: x\r\nContent-Type:\r\n\r\n";
  auto req = restez::request_parser::ParseHttp::parseHttp(raw);
  if (!req) {
    std::cout << "parse failed\n";
    return 0;
  }
  std::cout << "ct entries: " << req->body.request_metadata.at("content-type").size() << "\n" << std::flush;
  restez::ApiDispatcher d;
  auto r = d.dispatch(*req);
  std::cout << r.body << "\n";
}
