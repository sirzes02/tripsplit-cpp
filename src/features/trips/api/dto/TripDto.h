#pragma once

#include <json/value.h>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"

namespace tripsplit::trips {

// Request and response bodies of the trips API. Lists use api::PageJson with toJson(Trip) for each item.
struct TripDto {
    [[nodiscard]] static NewTrip fromJson(const Json::Value& json);
    [[nodiscard]] static Json::Value toJson(const Trip& trip);
};

} // namespace tripsplit::trips
