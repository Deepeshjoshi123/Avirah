#pragma once

#include <cstdint>
#include <string>

namespace avirah::foundation {

class CorrelationId {
 public:
  explicit CorrelationId(std::uint64_t value = 0) noexcept : value_(value) {}

  [[nodiscard]] std::uint64_t value() const noexcept { return value_; }
  [[nodiscard]] std::string text() const { return std::to_string(value_); }

  friend bool operator==(CorrelationId, CorrelationId) = default;

 private:
  std::uint64_t value_;
};

}  // namespace avirah::foundation
