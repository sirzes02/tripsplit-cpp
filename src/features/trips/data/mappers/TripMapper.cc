#include "features/trips/data/mappers/TripMapper.h"

#include "Trips.h"
#include "features/trips/domain/models/Trip.h"
#include "shared/db/StoredValues.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::trips {

namespace {

constexpr auto kTable = "trips";

} // namespace

Trip TripMapper::toDomain(const drogon_model::sqlite3::Trips& model) {
    return Trip{.id = model.getValueOfId(),
                .name = model.getValueOfName(),
                .destination = model.getValueOfDestination(),
                .startDate = shared::parseStoredDate(model.getValueOfStartDate(), kTable),
                .endDate = shared::parseStoredDate(model.getValueOfEndDate(), kTable),
                .createdAt = shared::parseStoredTimestamp(model.getValueOfCreatedAt(), kTable),
                .updatedAt = shared::parseStoredTimestamp(model.getValueOfUpdatedAt(), kTable),
                .version = model.getValueOfVersion()};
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
    model.setVersion(trip.version);

    return model;
}

} // namespace tripsplit::trips
