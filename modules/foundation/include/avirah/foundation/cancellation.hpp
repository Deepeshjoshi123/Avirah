#pragma once

#include <atomic>
#include <memory>
#include <string_view>

#include "avirah/foundation/result.hpp"

namespace avirah::foundation {

class CancellationToken {
 public:
  CancellationToken() = default;

  [[nodiscard]] bool is_cancelled() const noexcept {
    return state_ && state_->cancelled.load(std::memory_order_acquire);
  }

 private:
  struct State {
    std::atomic<bool> cancelled{false};
  };

  explicit CancellationToken(std::shared_ptr<State> state) : state_(std::move(state)) {}
  std::shared_ptr<State> state_;

  friend class CancellationSource;
};

class CancellationSource {
 public:
  CancellationSource() : state_(std::make_shared<CancellationToken::State>()) {}

  [[nodiscard]] CancellationToken token() const { return CancellationToken{state_}; }

  void cancel() noexcept { state_->cancelled.store(true, std::memory_order_release); }

 private:
  std::shared_ptr<CancellationToken::State> state_;
};

inline Result<void> cancellation_result(const CancellationToken& token,
                                        std::string_view operation) {
  if (token.is_cancelled()) {
    return make_error(ErrorCode::cancelled, "operation was cancelled", operation);
  }
  return {};
}

}  // namespace avirah::foundation
