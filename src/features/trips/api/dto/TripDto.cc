#include "features/trips/api/dto/TripDto.h"

#include <chrono>
#include <string>
#include <vector>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "shared/errors/ValidationError.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::trips {

namespace {

std::string requireString(const Json::Value& json, const std::string& field) {
    const Json::Value& value = json[field];

    if (!value.isString()) {
        throw shared::ValidationError(field + " must be a string");
    }

    return value.asString();
}

std::chrono::year_month_day requireDate(const Json::Value& json, const std::string& field) {
    const auto date = shared::parseDate(requireString(json, field));

    if (!date) {
        throw shared::ValidationError(field + " must be a date (YYYY-MM-DD)");
    }

    return *date;
}

} // namespace

NewTrip TripDto::fromJson(const Json::Value& json) {
    if (!json.isObject()) {
        throw shared::ValidationError("Body must be a JSON object");
    }

    return NewTrip{.name = requireString(json, "name"),
                   .destination = requireString(json, "destination"),
                   .startDate = requireDate(json, "startDate"),
                   .endDate = requireDate(json, "endDate")};
}

Json::Value TripDto::toJson(const Trip& trip) {
    Json::Value json;
    json["id"] = trip.id;
    json["name"] = trip.name;
    json["destination"] = trip.destination;
    json["startDate"] = shared::formatDate(trip.startDate);
    json["endDate"] = shared::formatDate(trip.endDate);
    json["createdAt"] = shared::formatTimestamp(trip.createdAt);

    return json;
}

Json::Value TripDto::toJson(const std::vector<Trip>& trips) {
    Json::Value items(Json::arrayValue);

    for (const auto& trip : trips) {
        items.append(toJson(trip));
    }

    Json::Value json;
    json["trips"] = items;

    return json;
}

} // namespace tripsplit::trips
