#pragma once

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

#include "avirah/foundation/result.hpp"

namespace avirah::foundation {

struct ByteQuantity {
  std::uint64_t value{};

  friend bool operator==(ByteQuantity, ByteQuantity) = default;
};

struct CpuQuantity {
  std::uint64_t milli{};

  friend bool operator==(CpuQuantity, CpuQuantity) = default;
};

struct DurationQuantity {
  std::uint64_t milliseconds{};

  friend bool operator==(DurationQuantity, DurationQuantity) = default;
};

namespace detail {

inline Result<std::uint64_t> parse_unsigned(std::string_view text,
                                             std::string_view operation) {
  if (text.empty()) {
    return make_error(ErrorCode::invalid_argument, "value is empty", operation);
  }
  std::uint64_t value{};
  const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
  if (result.ec == std::errc::result_out_of_range) {
    return make_error(ErrorCode::overflow, "value is too large", operation);
  }
  if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) {
    return make_error(ErrorCode::invalid_argument, "value is not an unsigned integer",
                      operation);
  }
  return value;
}

}  // namespace detail

inline Result<ByteQuantity> parse_bytes(std::string_view text) {
  constexpr std::string_view suffixes[] = {"KiB", "MiB", "GiB", "B"};
  constexpr std::uint64_t multipliers[] = {1024ULL, 1024ULL * 1024ULL,
                                           1024ULL * 1024ULL * 1024ULL, 1ULL};
  for (std::size_t index = 0; index < 4; ++index) {
    if (text.ends_with(suffixes[index])) {
      const auto number = detail::parse_unsigned(
          text.substr(0, text.size() - suffixes[index].size()), "parse_bytes");
      if (!number) return number.error();
      if (number.value() > std::numeric_limits<std::uint64_t>::max() / multipliers[index]) {
        return make_error(ErrorCode::overflow, "byte quantity overflows", "parse_bytes");
      }
      return ByteQuantity{number.value() * multipliers[index]};
    }
  }
  return make_error(ErrorCode::invalid_argument, "unsupported byte suffix", "parse_bytes");
}

inline Result<CpuQuantity> parse_cpu(std::string_view text) {
  if (!text.ends_with("m")) {
    return make_error(ErrorCode::invalid_argument, "CPU quantity must use milli-CPUs",
                      "parse_cpu");
  }
  const auto value = detail::parse_unsigned(text.substr(0, text.size() - 1), "parse_cpu");
  if (!value) return value.error();
  return CpuQuantity{value.value()};
}

inline Result<DurationQuantity> parse_duration_ms(std::string_view text) {
  if (!text.ends_with("ms")) {
    return make_error(ErrorCode::invalid_argument, "duration must use milliseconds",
                      "parse_duration_ms");
  }
  const auto value =
      detail::parse_unsigned(text.substr(0, text.size() - 2), "parse_duration_ms");
  if (!value) return value.error();
  return DurationQuantity{value.value()};
}

}  // namespace avirah::foundation
