#include "features/trips/data/mappers/TripMapper.h"

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>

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
                .createdAt = requireTimestamp(model.getValueOfCreatedAt()),
                .updatedAt = requireTimestamp(model.getValueOfUpdatedAt()),
                .version = static_cast<std::int64_t>(model.getValueOfVersion())};
}

drogon_model::sqlite3::Trips TripMapper::toModel(const Trip& trip) {
    drogon_model::sqlite3::Trips model;
    model.setId(trip.id);
    model.setName(trip.name);
    model.setDestination(trip.destination);
    model.setStartDate(shared::formatDate(trip.startDate));
    model.setEndDate(shared::formatDate(trip.endDate));
    model.setCreatedAt(shared::formatTimestamp(trip.createdAt));
    model.setUpdatedAt(shared::formatTimestamp(trip.updatedAt));
    // The generated column type depends on drogon_ctl's mapping of INTEGER; convert to whatever it is
    using StoredVersion = std::remove_cvref_t<decltype(model.getValueOfVersion())>;
    model.setVersion(static_cast<StoredVersion>(trip.version));

    return model;
}

} // namespace tripsplit::trips
