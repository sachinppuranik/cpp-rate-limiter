// test_rate_limiter.cpp
//
// Minimal assert-based tests. No external test framework dependency,
// so this builds and runs anywhere a C++17 compiler is available.

#include "rate_limiter.hpp"

#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
#include <atomic>

void testBurstCapacityRespected() {
    rl::TokenBucketRateLimiter limiter(/*capacity=*/5, /*refillRatePerSecond=*/1.0);

    int allowed = 0;
    for (int i = 0; i < 10; ++i) {
        if (limiter.tryAcquire()) {
            ++allowed;
        }
    }

    // Bucket starts full at capacity (5), so exactly 5 of the first 10
    // rapid-fire calls should succeed before tokens run out.
    assert(allowed == 5);
    std::cout << "testBurstCapacityRespected passed\n";
}

void testRefillOverTime() {
    rl::TokenBucketRateLimiter limiter(/*capacity=*/2, /*refillRatePerSecond=*/10.0);

    // Drain the bucket.
    assert(limiter.tryAcquire());
    assert(limiter.tryAcquire());
    assert(!limiter.tryAcquire());

    // At 10 tokens/sec, waiting 150ms should refill ~1.5 tokens.
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    assert(limiter.tryAcquire());

    std::cout << "testRefillOverTime passed\n";
}

void testConcurrentAcquireStaysWithinCapacity() {
    constexpr std::uint64_t capacity = 100;
    rl::TokenBucketRateLimiter limiter(capacity, /*refillRatePerSecond=*/0.0);

    std::atomic<int> successCount{0};
    std::vector<std::thread> threads;
    threads.reserve(8);

    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&limiter, &successCount]() {
            for (int i = 0; i < 50; ++i) {
                if (limiter.tryAcquire()) {
                    successCount.fetch_add(1, std::memory_order_relaxed);
                }
            }
        });
    }

    for (auto& th : threads) {
        th.join();
    }

    // With zero refill rate, no more than `capacity` acquisitions can
    // succeed across all threads combined, regardless of scheduling.
    assert(successCount.load() == static_cast<int>(capacity));
    std::cout << "testConcurrentAcquireStaysWithinCapacity passed\n";
}

int main() {
    testBurstCapacityRespected();
    testRefillOverTime();
    testConcurrentAcquireStaysWithinCapacity();

    std::cout << "All rate limiter tests passed.\n";
    return 0;
}
