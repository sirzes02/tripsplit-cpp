#pragma once

#include <chrono>

#include "shared/time/Clock.h"

namespace tripsplit::shared {

// The real clock (UTC), used by the server.
class SystemClock final : public Clock {
public:
    [[nodiscard]] std::chrono::sys_seconds now() const override;
};

} // namespace tripsplit::shared
