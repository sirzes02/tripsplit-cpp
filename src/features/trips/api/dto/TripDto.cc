#include "features/trips/api/dto/TripDto.h"

#include "api/json/JsonFields.h"
#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::trips {

NewTrip TripDto::fromJson(const Json::Value& json) {
    api::requireObject(json);

    return NewTrip{.name = api::requireString(json, "name"),
                   .destination = api::requireString(json, "destination"),
                   .startDate = api::requireDate(json, "startDate"),
                   .endDate = api::requireDate(json, "endDate")};
}

Json::Value TripDto::toJson(const Trip& trip) {
    Json::Value json;
    json["id"] = trip.id;
    json["name"] = trip.name;
    json["destination"] = trip.destination;
    json["startDate"] = shared::formatDate(trip.startDate);
    json["endDate"] = shared::formatDate(trip.endDate);
    json["createdAt"] = shared::formatTimestamp(trip.createdAt);
    json["updatedAt"] = shared::formatTimestamp(trip.updatedAt);
    json["version"] = static_cast<Json::Int64>(trip.version);

    return json;
}

} // namespace tripsplit::trips
