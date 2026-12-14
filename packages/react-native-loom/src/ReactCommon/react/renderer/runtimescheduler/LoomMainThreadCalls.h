/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>

namespace facebook::react {

/**
 * Work that a thread must have run on the main thread before it goes on: library code that Loom calls off
 * the main thread (a component's measure that uses UIKit) runs there instead, so it never has to wait for a
 * main thread that is itself waiting.
 *
 * The caller blocks until the work has run. The main thread runs it when idle and from every wait of its own
 * on another thread, so no wait can close a cycle through it.
 */
class LoomMainThreadCalls final {
 public:
  using Hook = void (*)();

  /**
   * Off the main thread: runs \p work there and returns once it has run. After posting it calls the wake hook
   * (`setWakeHook`), which wakes main-thread waiters and schedules an idle main thread. Once \p withdraw holds
   * (checked after `wakePosters`), work the main thread has not started is taken back: false, and the caller
   * runs it.
   */
  template <typename Withdraw>
  static bool run(const std::function<void()>& work, Withdraw&& withdraw) {
    auto& queue = state();
    Call call{&work};
    {
      std::lock_guard lock(queue.mutex);
      queue.calls.push_back(&call);
      queue.pending.fetch_add(1, std::memory_order_release);
    }
    queue.cv.notify_all();
    if (const auto hook = wakeHook().load(std::memory_order_acquire)) {
      hook();
    }
    std::unique_lock lock(queue.mutex);
    queue.cv.wait(lock, [&] { return call.done || (!call.started && withdraw()); });
    if (call.done) {
      return true;
    }
    queue.calls.erase(std::find(queue.calls.begin(), queue.calls.end(), &call));
    queue.pending.fetch_sub(1, std::memory_order_relaxed);
    return false;
  }

  /** Wakes the threads waiting in `run`, to check their `withdraw` again. */
  static void wakePosters() {
    auto& queue = state();
    { std::lock_guard lock(queue.mutex); }
    queue.cv.notify_all();
  }

  /** Main thread only: runs the work posted so far. True when it ran any. */
  static bool serve() {
    auto& queue = state();
    bool ran = false;
    for (;;) {
      Call* call;
      {
        std::lock_guard lock(queue.mutex);
        if (queue.calls.empty()) {
          return ran;
        }
        call = queue.calls.front();
        queue.calls.pop_front();
        queue.pending.fetch_sub(1, std::memory_order_relaxed);
        call->started = true;
      }
      (*call->work)();
      ran = true;
      {
        std::lock_guard lock(queue.mutex);
        call->done = true;
      }
      queue.cv.notify_all();
    }
  }

  /**
   * Main thread: runs the work posted so far, if any. One relaxed load when there is none, so it can sit on
   * paths JavaScript takes for every node: a call never waits for a JavaScript task to end.
   */
  static void servePending() {
    if (state().pending.load(std::memory_order_acquire) != 0 && onMainThread()) {
      serve();
    }
  }

  /** Wakes `waitServing` callers to check their condition again (one load when there are none). */
  static void wakeWaiters() {
    auto& queue = state();
    if (queue.waiting.load() != 0) {
      {
        std::lock_guard lock(queue.mutex);
        ++queue.wakes;
      }
      queue.cv.notify_all();
    }
  }

  /** Called, on the posting thread, after each posted call (any thread): wakes main-thread waiters. */
  static void setWakeHook(Hook hook) {
    wakeHook().store(hook, std::memory_order_release);
  }

  /** Whether the calling thread is the main thread, as the renderer reports it. */
  static void setIsMainThread(bool (*isMain)()) {
    isMainHook().store(isMain, std::memory_order_release);
  }
  static bool onMainThread() {
    const auto isMain = isMainHook().load(std::memory_order_acquire);
    return isMain != nullptr && isMain();
  }

  /**
   * Main thread: waits until \p done holds, running posted work meanwhile. For a main-thread wait on another
   * thread that may itself be waiting for posted work. \p done is checked at least every millisecond.
   */
  template <typename Done>
  static void waitServing(Done&& done) {
    using namespace std::chrono_literals;
    auto& queue = state();
    // Counted before `done` is checked: a change after the check then always wakes this thread.
    queue.waiting.fetch_add(1);
    for (;;) {
      serve();
      uint64_t wakes;
      {
        std::lock_guard lock(queue.mutex);
        wakes = queue.wakes;
      }
      if (done()) {
        break;
      }
      std::unique_lock lock(queue.mutex);
      queue.cv.wait_for(lock, 1ms, [&] { return !queue.calls.empty() || queue.wakes != wakes; });
    }
    queue.waiting.fetch_sub(1);
  }

 private:
  struct Call {
    const std::function<void()>* work;
    bool started{false};
    bool done{false};
  };
  struct State {
    std::mutex mutex;
    std::condition_variable cv;
    std::deque<Call*> calls;
    uint64_t wakes{0};
    std::atomic<uint32_t> pending{0};
    std::atomic<uint32_t> waiting{0};
  };
  static State& state() {
    static State state;
    return state;
  }
  static std::atomic<Hook>& wakeHook() {
    static std::atomic<Hook> hook{nullptr};
    return hook;
  }
  static std::atomic<bool (*)()>& isMainHook() {
    static std::atomic<bool (*)()> hook{nullptr};
    return hook;
  }
};

} // namespace facebook::react
