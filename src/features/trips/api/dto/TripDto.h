#pragma once

#include <json/value.h>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"

namespace tripsplit::trips {

struct TripDto {
    [[nodiscard]] static NewTrip fromJson(const Json::Value& json);
    [[nodiscard]] static Json::Value toJson(const Trip& trip);
};

} // namespace tripsplit::trips
