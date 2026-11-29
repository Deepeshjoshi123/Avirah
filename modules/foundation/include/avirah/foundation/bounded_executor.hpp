#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

#include "avirah/foundation/result.hpp"

namespace avirah::foundation {

enum class TaskPriority { normal, control };

class BoundedExecutor {
 public:
  using Task = std::function<void()>;

  explicit BoundedExecutor(std::size_t worker_count, std::size_t capacity)
      : capacity_(capacity) {
    if (worker_count == 0 || capacity == 0) {
      throw std::invalid_argument("executor requires workers and capacity");
    }
    workers_.reserve(worker_count);
    for (std::size_t index = 0; index < worker_count; ++index) {
      workers_.emplace_back([this] { run(); });
    }
  }

  ~BoundedExecutor() { shutdown(); }

  BoundedExecutor(const BoundedExecutor&) = delete;
  BoundedExecutor& operator=(const BoundedExecutor&) = delete;

  [[nodiscard]] Result<void> submit(Task task,
                                    TaskPriority priority = TaskPriority::normal) {
    if (!task) {
      return make_error(ErrorCode::invalid_argument, "task is empty", "submit");
    }
    {
      std::lock_guard lock(mutex_);
      if (stopping_) {
        return make_error(ErrorCode::shutting_down, "executor is stopping", "submit");
      }
      if (queued_ >= capacity_) {
        return make_error(ErrorCode::queue_full, "executor queue is full", "submit");
      }
      (priority == TaskPriority::control ? control_tasks_ : normal_tasks_)
          .push_back(std::move(task));
      ++queued_;
    }
    condition_.notify_one();
    return {};
  }

  void shutdown() noexcept {
    {
      std::lock_guard lock(mutex_);
      if (stopping_) return;
      stopping_ = true;
    }
    condition_.notify_all();
    for (auto& worker : workers_) {
      if (worker.joinable()) worker.join();
    }
  }

  [[nodiscard]] std::size_t queued_tasks() const noexcept {
    std::lock_guard lock(mutex_);
    return queued_;
  }

 private:
  void run() noexcept {
    while (true) {
      Task task;
      {
        std::unique_lock lock(mutex_);
        condition_.wait(lock, [this] {
          return stopping_ || !control_tasks_.empty() || !normal_tasks_.empty();
        });
        if (control_tasks_.empty() && normal_tasks_.empty()) {
          if (stopping_) return;
          continue;
        }
        auto& queue = control_tasks_.empty() ? normal_tasks_ : control_tasks_;
        task = std::move(queue.front());
        queue.pop_front();
        --queued_;
      }
      try {
        task();
      } catch (...) {
      }
    }
  }

  const std::size_t capacity_;
  mutable std::mutex mutex_;
  std::condition_variable condition_;
  std::deque<Task> control_tasks_;
  std::deque<Task> normal_tasks_;
  std::vector<std::thread> workers_;
  std::size_t queued_{};
  bool stopping_{false};
};

}  // namespace avirah::foundation
