# cpp-rate-limiter

A thread-safe Token Bucket rate limiter in modern C++17.

## Why Token Bucket

Token Bucket allows short bursts up to a configurable capacity while
enforcing a sustained average rate over time — the common choice for
API gateways, per-client throttling, and protecting downstream systems
from traffic spikes without rejecting every request the moment load
increases.

## Design

- **No background thread.** Tokens are refilled lazily, computed from
  elapsed wall-clock time on each call. This avoids the lifecycle
  complexity of owning a ticking thread and keeps the limiter safe to
  construct and destroy freely.
- **Single mutex, short critical section.** The lock only guards a few
  arithmetic operations (elapsed time, token math), so contention under
  concurrent load stays low.
- **Non-blocking `tryAcquire()`.** The limiter never blocks a caller.
  Retry, backoff, or queueing policy is left to the call site, since the
  right behavior on rejection depends on context (an HTTP handler wants
  a 429, a background job might want to sleep and retry).

## Usage

```cpp
#include "rate_limiter.hpp"

// 100 request burst capacity, sustained rate of 20 requests/sec
rl::TokenBucketRateLimiter limiter(100, 20.0);

if (limiter.tryAcquire()) {
    // proceed
} else {
    // reject or retry
}
```

## Build and test

```bash
mkdir build && cd build
cmake ..
make
./test_rate_limiter
```

## Complexity

- `tryAcquire()`: O(1)
- `availableTokens()`: O(1)

Both are thread-safe under concurrent calls from any number of threads.
