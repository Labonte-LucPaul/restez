//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_SERVE_HPP
#define RESTEZ_SERVE_HPP
#include <memory>

#include "api_dispatcher.hpp"

namespace restez {
namespace net {
class Server;
}

class Serve final {
 public:
  Serve() = delete;
  Serve(std::uint16_t port, unsigned int thread_count, std::shared_ptr<const ApiDispatcher> dispatcher);
  ~Serve();
  void run() const;
  void stop() const;

 private:
  std::unique_ptr<restez::net::Server> server_{nullptr};
};

}  // namespace restez

#endif  // RESTEZ_SERVE_HPP
