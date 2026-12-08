#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace tripsplit::trips {

struct Trip {
    std::string id;
    std::string name;
    std::string destination;
    std::chrono::year_month_day startDate;
    std::chrono::year_month_day endDate;
    std::chrono::sys_seconds createdAt{};
    std::chrono::sys_seconds updatedAt{};
    // Starts at 1 and goes up by one on every update; clients send it back (If-Match) to avoid overwriting changes.
    std::int64_t version = 1;
};

} // namespace tripsplit::trips
