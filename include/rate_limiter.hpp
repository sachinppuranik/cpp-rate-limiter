// rate_limiter.hpp
//
// Thread-safe Token Bucket rate limiter.
//
// Design notes:
//   - Tokens refill lazily on each call based on elapsed wall-clock time,
//     rather than via a background timer thread. This avoids owning a
//     thread's lifecycle and keeps the limiter safe to use from any
//     number of caller threads without a dedicated ticking mechanism.
//   - A single mutex guards the bucket state (token count, last refill
//     timestamp). The critical section is a handful of arithmetic
//     operations, so contention cost is low even under concurrent load.
//   - tryAcquire() is non-blocking: it returns immediately with true/false
//     rather than making the caller wait. Blocking-with-timeout is left
//     to the caller, since blocking policy is a decision that depends on
//     the call site (retry with backoff vs. reject immediately vs. queue).

#pragma once

#include <chrono>
#include <mutex>
#include <cstdint>
#include <algorithm>

namespace rl {

class TokenBucketRateLimiter {
public:
    // capacity: maximum number of tokens the bucket can hold (burst size)
    // refillRatePerSecond: tokens added per second (sustained rate)
    TokenBucketRateLimiter(std::uint64_t capacity, double refillRatePerSecond)
        : capacity_(capacity),
          refillRatePerSecond_(refillRatePerSecond),
          tokens_(static_cast<double>(capacity)),
          lastRefill_(Clock::now()) {}

    // Attempts to consume `cost` tokens. Returns true if the request is
    // allowed (tokens were available and deducted), false if it should
    // be rejected or retried by the caller.
    bool tryAcquire(std::uint64_t cost = 1) {
        std::lock_guard<std::mutex> lock(mutex_);
        refillLocked();

        if (tokens_ >= static_cast<double>(cost)) {
            tokens_ -= static_cast<double>(cost);
            return true;
        }
        return false;
    }

    // Returns the current token count, rounded down. Useful for metrics
    // and for callers that want to expose remaining-quota headers
    // (e.g. an HTTP API returning X-RateLimit-Remaining).
    std::uint64_t availableTokens() {
        std::lock_guard<std::mutex> lock(mutex_);
        refillLocked();
        return static_cast<std::uint64_t>(tokens_);
    }

private:
    using Clock = std::chrono::steady_clock;

    // Must be called while holding mutex_.
    void refillLocked() {
        const auto now = Clock::now();
        const double elapsedSeconds =
            std::chrono::duration<double>(now - lastRefill_).count();

        if (elapsedSeconds <= 0.0) {
            return;
        }

        const double newTokens = elapsedSeconds * refillRatePerSecond_;
        tokens_ = std::min(static_cast<double>(capacity_), tokens_ + newTokens);
        lastRefill_ = now;
    }

    const std::uint64_t capacity_;
    const double refillRatePerSecond_;

    double tokens_;
    Clock::time_point lastRefill_;
    std::mutex mutex_;
};

}  // namespace rl
