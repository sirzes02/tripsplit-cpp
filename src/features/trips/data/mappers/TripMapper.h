#pragma once

#include "Trips.h"
#include "features/trips/domain/models/Trip.h"

namespace tripsplit::trips {

struct TripMapper {
    [[nodiscard]] static Trip toDomain(const drogon_model::sqlite3::Trips& model);
    [[nodiscard]] static drogon_model::sqlite3::Trips toModel(const Trip& trip);
};

} // namespace tripsplit::trips
