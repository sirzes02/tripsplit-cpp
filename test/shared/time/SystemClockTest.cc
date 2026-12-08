#include "shared/time/SystemClock.h"

#include <chrono>

#include <drogon/drogon_test.h>

DROGON_TEST(SystemClockReturnsCurrentTimeInWholeSeconds) {
    const tripsplit::shared::SystemClock clock;
    const auto before = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());

    const auto now = clock.now();

    CHECK(now >= before);
    CHECK(now <= before + std::chrono::seconds{1});
}
