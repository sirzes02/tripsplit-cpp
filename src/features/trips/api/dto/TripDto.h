#pragma once

#include <json/value.h>

#include "api/openapi/Schema.h"
#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"

namespace tripsplit::trips {

// Request and response bodies of the trips API. Lists use api::PageJson with toJson(Trip) for each item.
struct TripDto {
    [[nodiscard]] static NewTrip fromJson(const Json::Value& json);
    [[nodiscard]] static Json::Value toJson(const Trip& trip);

    // OpenAPI schemas of the bodies (docs/openapi.json, api::openapi::DocumentedInputDto): Trip is what toJson writes,
    // TripInput what fromJson reads. TripDtoTest checks them against both.
    static constexpr auto kSchemaName = "Trip";
    [[nodiscard]] static api::openapi::Schema schema();
    [[nodiscard]] static api::openapi::Schema inputSchema();
};

} // namespace tripsplit::trips
