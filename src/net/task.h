//
// Created by luc on 2026-11-15.
//

#ifndef RESTEZ_NET_TASK_H
#define RESTEZ_NET_TASK_H
#include <cassert>
#include <coroutine>
#include <exception>
#include <utility>

namespace restez::net {
struct DetachedTask {
  struct promise_type {
    DetachedTask get_return_object() noexcept { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }  // Autodestruction
    void unhandled_exception() noexcept { std::terminate(); }
    void return_void() noexcept {}
  };
};

struct [[nodiscard]] ScopedTask {
  struct promise_type {
    ScopedTask get_return_object() noexcept {
      return ScopedTask{std::coroutine_handle<promise_type>::from_promise(*this)};
    };
    std::suspend_never initial_suspend() noexcept { return {}; };
    std::suspend_always final_suspend() noexcept { return {}; };
    void unhandled_exception() noexcept {
      assert(false && "Task");
      // std::terminate();
    };
    void return_void() noexcept {}
  };
  std::coroutine_handle<promise_type> handle;

  explicit ScopedTask(const std::coroutine_handle<promise_type> handle) noexcept : handle(handle) {}
  ScopedTask(const ScopedTask&) = delete;
  ScopedTask(ScopedTask&& other) noexcept : handle(std::exchange(other.handle, nullptr)) {}
  ScopedTask& operator=(const ScopedTask&) = delete;

  ~ScopedTask() {
    if (handle) handle.destroy();
  }
};
}  // namespace restez::net
#endif  // RESTEZ_NET_TASK_H
