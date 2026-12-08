#include "shared/time/SystemClock.h"

#include <chrono>

namespace tripsplit::shared {

std::chrono::sys_seconds SystemClock::now() const {
    return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
}

} // namespace tripsplit::shared
