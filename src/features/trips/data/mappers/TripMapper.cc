#include "features/trips/data/mappers/TripMapper.h"

#include <chrono>
#include <stdexcept>
#include <string>

#include "Trips.h"
#include "features/trips/domain/models/Trip.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::trips {

namespace {

std::chrono::year_month_day requireDate(const std::string& text) {
    const auto date = shared::parseDate(text);

    if (!date) {
        throw std::runtime_error("Invalid date stored in trips: " + text);
    }

    return *date;
}

std::chrono::sys_seconds requireTimestamp(const std::string& text) {
    const auto timestamp = shared::parseTimestamp(text);

    if (!timestamp) {
        throw std::runtime_error("Invalid timestamp stored in trips: " + text);
    }

    return *timestamp;
}

} // namespace

Trip TripMapper::toDomain(const drogon_model::sqlite3::Trips& model) {
    return Trip{.id = model.getValueOfId(),
                .name = model.getValueOfName(),
                .destination = model.getValueOfDestination(),
                .startDate = requireDate(model.getValueOfStartDate()),
                .endDate = requireDate(model.getValueOfEndDate()),
                .createdAt = requireTimestamp(model.getValueOfCreatedAt())};
}

drogon_model::sqlite3::Trips TripMapper::toModel(const Trip& trip) {
    drogon_model::sqlite3::Trips model;
    model.setId(trip.id);
    model.setName(trip.name);
    model.setDestination(trip.destination);
    model.setStartDate(shared::formatDate(trip.startDate));
    model.setEndDate(shared::formatDate(trip.endDate));
    model.setCreatedAt(shared::formatTimestamp(trip.createdAt));

    return model;
}

} // namespace tripsplit::trips
