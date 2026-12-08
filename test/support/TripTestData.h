#pragma once

#include <chrono>
#include <string>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"

namespace tripsplit::trips::testdata {

inline std::chrono::year_month_day date(int year, unsigned month, unsigned day) {
    return std::chrono::year_month_day{std::chrono::year{year}, std::chrono::month{month}, std::chrono::day{day}};
}

inline NewTrip makeNewTrip() {
    return NewTrip{
        .name = "Cartagena",
        .destination = "Colombia",
        .startDate = date(2027, 1, 10),
        .endDate = date(2027, 1, 15),
    };
}

inline Trip makeTrip(std::string id) {
    return Trip{
        .id = std::move(id),
        .name = "Cartagena",
        .destination = "Colombia",
        .startDate = date(2027, 1, 10),
        .endDate = date(2027, 1, 15),
        .createdAt = {},
        .updatedAt = {},
        .version = 1,
    };
}

} // namespace tripsplit::trips::testdata
