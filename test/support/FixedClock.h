#pragma once

#include <chrono>

#include "shared/time/Clock.h"

namespace tripsplit::testsupport {

// 2027-01-01T09:30:00Z: the time the repository tests start their FixedClock at.
inline constexpr std::chrono::sys_seconds kNow =
    std::chrono::sys_days{std::chrono::year{2027} / 1 / 1} + std::chrono::hours{9} + std::chrono::minutes{30};

// A clock that returns a set time and only moves when the test says so.
class FixedClock final : public shared::Clock {
public:
    explicit FixedClock(std::chrono::sys_seconds time) : time_(time) {}

    [[nodiscard]] std::chrono::sys_seconds now() const override { return time_; }

    void set(std::chrono::sys_seconds time) { time_ = time; }
    void advance(std::chrono::seconds duration) { time_ += duration; }

private:
    std::chrono::sys_seconds time_;
};

} // namespace tripsplit::testsupport
