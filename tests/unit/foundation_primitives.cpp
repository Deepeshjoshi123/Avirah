#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <thread>

#include "avirah/foundation/bounded_executor.hpp"
#include "avirah/foundation/cancellation.hpp"
#include "avirah/foundation/clock.hpp"
#include "avirah/foundation/quantity.hpp"
#include "avirah/foundation/random_source.hpp"

using namespace std::chrono_literals;

int main() {
  using namespace avirah::foundation;

  const auto memory = parse_bytes("512MiB");
  assert(memory && memory.value().value == 512ULL * 1024ULL * 1024ULL);
  const auto cpu = parse_cpu("500m");
  assert(cpu && cpu.value().milli == 500);
  const auto duration = parse_duration_ms("250ms");
  assert(duration && duration.value().milliseconds == 250);
  assert(!parse_bytes("18446744073709551616MiB"));
  assert(!parse_duration_ms("-1ms"));

  FakeClock clock;
  const auto start = clock.now();
  clock.advance(125ms);
  assert(clock.now() - start == 125ms);

  CancellationSource source;
  const auto token = source.token();
  assert(!token.is_cancelled());
  source.cancel();
  assert(token.is_cancelled());
  assert(!cancellation_result(token, "test"));

  RetryRandomSource first(42);
  RetryRandomSource second(42);
  assert(first.uniform(1000) == second.uniform(1000));

  std::atomic<bool> release{false};
  std::atomic<int> normal_runs{0};
  BoundedExecutor executor(1, 2);
  assert(executor.submit([&release] {
    while (!release.load(std::memory_order_acquire)) std::this_thread::yield();
  }));
  assert(executor.submit([&normal_runs] { ++normal_runs; }));
  assert(!executor.submit([] {}));
  assert(!executor.submit([] {}, TaskPriority::control));
  release.store(true, std::memory_order_release);
  executor.shutdown();
  assert(normal_runs == 1);
  assert(!executor.submit([] {}));

  std::atomic<bool> blocker_started{false};
  std::atomic<bool> release_blocker{false};
  std::atomic<int> order{0};
  std::atomic<int> control_order{0};
  std::atomic<int> normal_order{0};
  BoundedExecutor priority_executor(1, 4);
  assert(priority_executor.submit([&] {
    blocker_started.store(true, std::memory_order_release);
    while (!release_blocker.load(std::memory_order_acquire)) std::this_thread::yield();
  }));
  while (!blocker_started.load(std::memory_order_acquire)) std::this_thread::yield();
  assert(priority_executor.submit([&] { normal_order.store(++order); }));
  assert(priority_executor.submit([&] { control_order.store(++order); },
                                 TaskPriority::control));
  release_blocker.store(true, std::memory_order_release);
  priority_executor.shutdown();
  assert(control_order == 1);
  assert(normal_order == 2);

  return 0;
}
