//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_EVENT_LOOP_HPP
#define RESTEZ_EVENT_LOOP_HPP

#include <atomic>
#include <coroutine>
#include <cstdint>
#include <set>
#include <stop_token>
#include <unordered_map>
#include <unordered_set>

namespace restez::net {

class EventLoop final {
 public:
  using Clock = std::chrono::steady_clock;
  using Duration = std::chrono::milliseconds;

  EventLoop();
  ~EventLoop();

  void arm(int file_descriptor, std::uint32_t events, std::coroutine_handle<> handle,
           std::optional<Duration> timeout = std::nullopt);
  void remove(int file_descriptor);
  [[nodiscard]] bool consumeTimeout(int file_descriptor) noexcept;
  void run(const std::stop_token& stop_token);
  void stop();

 private:
  void cancelTimer(int file_descriptor) noexcept;
  [[nodiscard]] int nextTimeoutMs() const noexcept;
  void processExpiredtimers();

  int event_poll_file_descriptor_;
  int stop_event_fd_;
  std::atomic_bool running_{true};
  std::unordered_map<int, std::coroutine_handle<>> waiters_;
  std::set<std::pair<Clock::time_point, int>> timers_;
  std::unordered_map<int, Clock::time_point> file_descriptor_deadlines_;
  std::unordered_set<int> timed_out_file_descriptors_;
};

}  // namespace restez::net

#endif  // RESTEZ_EVENT_LOOP_HPP
