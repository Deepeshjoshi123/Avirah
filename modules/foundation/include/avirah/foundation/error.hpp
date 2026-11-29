#pragma once

#include <string>
#include <string_view>
#include <utility>

namespace avirah::foundation {

enum class ErrorCode {
  invalid_argument,
  overflow,
  cancelled,
  queue_full,
  shutting_down,
  internal
};

struct Error {
  ErrorCode code{ErrorCode::internal};
  std::string message;
  std::string operation;

  Error() = default;
  Error(ErrorCode value, std::string text, std::string action = {})
      : code(value), message(std::move(text)), operation(std::move(action)) {}
};

inline Error make_error(ErrorCode code, std::string_view message,
                        std::string_view operation = {}) {
  return {code, std::string(message), std::string(operation)};
}

}  // namespace avirah::foundation
