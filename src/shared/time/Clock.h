#pragma once

#include <chrono>

namespace tripsplit::shared {

// The current time, behind an interface so tests can fix it (testsupport::FixedClock).
// Whole seconds: that is what the database stores ("YYYY-MM-DDTHH:MM:SSZ").
class Clock {
public:
    virtual ~Clock() = default;

    [[nodiscard]] virtual std::chrono::sys_seconds now() const = 0;
};

} // namespace tripsplit::shared
