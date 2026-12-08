#pragma once

#include <chrono>
#include <string>

namespace tripsplit::trips {

// The data a client provides to create or replace a trip; the repository assigns id, timestamps and version.
struct NewTrip {
    std::string name;
    std::string destination;
    std::chrono::year_month_day startDate;
    std::chrono::year_month_day endDate;
};

} // namespace tripsplit::trips
