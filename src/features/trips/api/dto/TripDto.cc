#include "features/trips/api/dto/TripDto.h"

#include "api/json/JsonFields.h"
#include "api/openapi/Fields.h"
#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/validators/TripValidator.h"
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

api::openapi::Schema TripDto::schema() {
    using api::openapi::Schema;
    namespace fields = api::openapi::fields;

    return Schema::object("A trip")
        .property("id", fields::id("Id of the trip"))
        .property("name", fields::text("Name of the trip", TripValidator::kMaxTextLength))
        .property("destination", fields::text("Where the trip goes", TripValidator::kMaxTextLength))
        .property("startDate", fields::date("First day of the trip"))
        .property("endDate", fields::date("Last day of the trip, on or after startDate"))
        .property("createdAt", fields::timestamp("When it was created"))
        .property("updatedAt", fields::timestamp("When it last changed"))
        .property("version", fields::version());
}

api::openapi::Schema TripDto::inputSchema() {
    using api::openapi::Schema;
    namespace fields = api::openapi::fields;

    return Schema::object("A new trip, or every field of a trip when replacing it with PUT")
        .property("name", fields::text("Name of the trip", TripValidator::kMaxTextLength))
        .property("destination", fields::text("Where the trip goes", TripValidator::kMaxTextLength))
        .property("startDate", fields::date("First day of the trip"))
        .property("endDate", fields::date("Last day of the trip, on or after startDate"));
}

} // namespace tripsplit::trips
