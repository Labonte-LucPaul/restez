//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_SERVER_HPP
#define RESTEZ_SERVER_HPP

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include "../api/api_dispatcher.hpp"

namespace restez::net {

class Server final {
 public:
  Server() noexcept;
  Server(std::uint16_t port, unsigned int worker_count, std::shared_ptr<const api::ApiDispatcher> dispatcher);
  ~Server() noexcept;

  void run();
  void stop();

 private:
  std::uint16_t port_;
  unsigned int worker_count_;
  std::shared_ptr<const api::ApiDispatcher> dispatcher_{nullptr};
  std::vector<std::jthread> workers_;
  std::atomic_bool shutdown_{false};
};

}  // namespace restez::net

#endif  // RESTEZ_SERVER_HPP
