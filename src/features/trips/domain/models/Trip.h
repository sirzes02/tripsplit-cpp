#pragma once

#include <chrono>
#include <string>

namespace tripsplit::trips {

struct Trip {
    std::string id;
    std::string name;
    std::string destination;
    std::chrono::year_month_day startDate;
    std::chrono::year_month_day endDate;
    std::chrono::sys_seconds createdAt;
};

} // namespace tripsplit::trips
