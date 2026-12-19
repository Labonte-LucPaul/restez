#include <iostream>

#include <sys/signalfd.h>
#include <chrono>
#include <csignal>
#include <format>
#include <log4lib/log4lib.hpp>
#include <string>
#include <string_view>

#include <log4lib/log4libbase.hpp>

#include "restez/restez.h"

using namespace std::chrono_literals;

class Logger final : public lfl::Log4LibBase {
 public:
  Logger() : lfl::Log4LibBase("restez-app") { setMinimalLogLevel(lfl::LogLevel::DEBUG); }
  ~Logger() override = default;

 protected:
  void logImpl(lfl::LogLevel, const std::string_view& message, std::source_location location) override {
    std::clog << message << " (" << location.file_name() << ")" << std::endl;
  }
};

int main() {
  sigset_t mask;
  sigemptyset(&mask);
  sigaddset(&mask, SIGINT);
  sigaddset(&mask, SIGTERM);
  sigaddset(&mask, SIGHUP);
  pthread_sigmask(SIG_BLOCK, &mask, nullptr);
  int sfd = signalfd(-1, &mask, SFD_CLOEXEC);

  lfl::Logger::set(std::make_shared<Logger>());
  auto logger = lfl::Logger::get("restez-app");
  logger->setMinimalLogLevel(lfl::LogLevel::DEBUG);

  auto dispatcher = std::make_shared<restez::Api>(logger);

  dispatcher->registerGet("/", [](const restez::HttpRequest&) {
    return restez::HttpResponse{.status_code = restez::HttpStatusCodes::OK,
                                .content_type = "application/text",
                                .headers = {},
                                .body = std::string(restez::toStatusText(restez::HttpStatusCodes::OK))};
  });
  dispatcher
    ->registerGet("/FrontPage",
                  [](const restez::HttpRequest&) {
                    return restez::HttpResponse{
                      .status_code = restez::HttpStatusCodes::ACCEPTED,
                      .content_type = "application/json",
                      .headers = {},
                      .body = std::format(R"({{"request_is": "{}"}})",
                                          std::string(restez::toStatusText(restez::HttpStatusCodes::ACCEPTED)))};
                  })
    .registerPatch("/FrontPage", [](const restez::HttpRequest&) {
      return restez::HttpResponse{
        .status_code = restez::HttpStatusCodes::ACCEPTED,
        .content_type = "application/json",
        .headers = {},
        .body = std::format(R"({{"request_is": "{}"}})",
                            std::string(restez::toStatusText(restez::HttpStatusCodes::CREATED)))};
    });
  dispatcher->registerPost("/add", [](const restez::HttpRequest& request) {
    std::string_view body = request.body.body;
    std::cout << body << std::endl;
    if (const auto& sp = body.find(','); sp != std::string_view::npos) {
      const std::string_view a = body.substr(0, sp);
      const std::string_view b = body.substr(sp + 1);
      auto c = std::stoi(std::string(a)) + std::stoi(std::string(b));
      return restez::HttpResponse{.status_code = restez::HttpStatusCodes::CREATED,
                                  .content_type = "application/json",
                                  .headers = {},
                                  .body = std::format(R"({{"result": "{}"}})", std::to_string(c))};
    }
    return restez::HttpResponse{};
  });

  dispatcher->registerPost("/temp", [&dispatcher](const restez::HttpRequest&) {
    const std::string path = "/tmp/asdf";
    dispatcher->registerGet(
      path,
      [](const restez::HttpRequest&) {
        return restez::HttpResponse{
          .status_code = restez::HttpStatusCodes::ACCEPTED,
          .content_type = "text/plain",
          .headers = {},
          .body = std::format(R"(Temporary Called!!! -> {})",
                              std::string(restez::toStatusText(restez::HttpStatusCodes::ACCEPTED)))};
      },
      {.expires_in = 15s});
    return restez::HttpResponse{.status_code = restez::HttpStatusCodes::OK,
                                .content_type = "application/json",
                                .headers = {},
                                .body = std::format(R"({{"temporary": "{}"}})", std::string(path))};
  });

  dispatcher->registerPost("/items",
                           [](const restez::HttpRequest& request) {
                             std::cout << request.body.body << std::endl;
                             return restez::HttpResponse{.status_code = restez::HttpStatusCodes::CREATED,
                                                         .content_type = "application/json",
                                                         .headers = {},
                                                         .body = std::format(R"({{"result": "Received Request"}})")};
                           },
                           {.timeout = 1ms});

  dispatcher->registerGet("/dynamic/{id}", [](const restez::HttpRequest& request) {
    std::cout << request.body.body << std::endl;
    const auto id = request.pathParameter("id");
    if (!id.has_value()) {
      return restez::HttpResponse{.status_code = restez::HttpStatusCodes::BAD_REQUEST,
                                  .content_type = "application/json",
                                  .headers = {},
                                  .body = std::format(R"({{"result": "Invalid Request"}})")};
    }
    return restez::HttpResponse{
      .status_code = restez::HttpStatusCodes::CREATED,
      .content_type = "application/json",
      .headers = {},
      .body = std::format(R"({{"result": "Received Request", "id": "{}"}})", std::string(id.value()))};
  });

  dispatcher->registerGet("/health", [](const restez::HttpRequest&) {
    return restez::HttpResponse{.status_code = restez::HttpStatusCodes::OK,
                                .content_type = "application/json",
                                .headers = {},
                                .body = R"({"status": "ok"})"};
  });
  dispatcher->registerGet("/user/{id}",
                          [](const restez::HttpRequest&) {
                            return restez::HttpResponse{.status_code = restez::HttpStatusCodes::OK,
                                                        .content_type = "application/json",
                                                        .headers = {},
                                                        .body = R"({"authenticated": "true"})"};
                          },
                          {.middlewares = {restez::middleware::make(restez::middleware::bearerAuth("secret-token"))}});

  dispatcher->registerMiddlewareNode(restez::middleware::requestLogger(logger))
    .registerMiddlewareNode(restez::middleware::corsAllowAll())
    //.registerMiddlewareNode(restez::middleware::bearerAuth("secret-token", {"/health", "/login"})0)
    ;

  auto v1 = dispatcher->group("/v1");
  v1.registerGet("/health", [](const restez::HttpRequest&) {
    return restez::HttpResponse{.status_code = restez::HttpStatusCodes::OK,
                                .content_type = "application/json",
                                .headers = {},
                                .body = R"({"health": "ok"})"};
  });

  auto admin = v1.group("/admin");
  admin.registerGet("/login", [](const restez::HttpRequest&) {
    return restez::HttpResponse{.status_code = restez::HttpStatusCodes::OK,
                                .content_type = "application/json",
                                .headers = {},
                                .body = R"({"login": "ok"})"};
  });
  admin.registerGet("/logout", [](const restez::HttpRequest&) {
    return restez::HttpResponse{.status_code = restez::HttpStatusCodes::OK,
                                .content_type = "application/json",
                                .headers = {},
                                .body = R"({"status": "ok"})"};
  });

  restez::Serve serve{6969, 1, dispatcher};
  serve.run();

  std::cerr << "Server Started!" << std::endl;

  signalfd_siginfo fdsi{};
  [[maybe_unused]] auto _ = read(sfd, &fdsi, sizeof(fdsi));
  close(sfd);

  std::cerr << "Server Stopped!" << std::endl;
  serve.stop();

  return 0;
}
