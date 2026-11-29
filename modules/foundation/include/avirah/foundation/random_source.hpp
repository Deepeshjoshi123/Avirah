#pragma once

#include <cstdint>
#include <random>

namespace avirah::foundation {

class RetryRandomSource {
 public:
  explicit RetryRandomSource(std::uint64_t seed) : engine_(seed) {}

  [[nodiscard]] std::uint64_t uniform(std::uint64_t upper_bound) {
    if (upper_bound == 0) return 0;
    std::uniform_int_distribution<std::uint64_t> distribution(0, upper_bound - 1);
    return distribution(engine_);
  }

 private:
  std::mt19937_64 engine_;
};

class SecureRandomSource {
 public:
  [[nodiscard]] std::uint64_t value() {
    std::random_device source;
    const auto high = static_cast<std::uint64_t>(source());
    const auto low = static_cast<std::uint64_t>(source());
    return (high << 32U) ^ low;
  }
};

}  // namespace avirah::foundation
