#pragma once

#include <chrono>
#include <mutex>

namespace avirah::foundation {

using SteadyTimePoint = std::chrono::steady_clock::time_point;
using Milliseconds = std::chrono::milliseconds;

class Clock {
 public:
  virtual ~Clock() = default;
  [[nodiscard]] virtual SteadyTimePoint now() const noexcept = 0;
};

class SystemClock final : public Clock {
 public:
  [[nodiscard]] SteadyTimePoint now() const noexcept override {
    return std::chrono::steady_clock::now();
  }
};

class FakeClock final : public Clock {
 public:
  explicit FakeClock(SteadyTimePoint initial = SteadyTimePoint{})
      : current_(initial) {}

  [[nodiscard]] SteadyTimePoint now() const noexcept override {
    std::lock_guard lock(mutex_);
    return current_;
  }

  void advance(Milliseconds amount) noexcept {
    std::lock_guard lock(mutex_);
    current_ += amount;
  }

 private:
  mutable std::mutex mutex_;
  SteadyTimePoint current_;
};

}  // namespace avirah::foundation
