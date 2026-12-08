#pragma once

#include <chrono>

#include "shared/time/Clock.h"

namespace tripsplit::testsupport {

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
