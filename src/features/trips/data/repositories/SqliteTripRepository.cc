#include "features/trips/data/repositories/SqliteTripRepository.h"

#include <chrono>
#include <utility>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/utils/Utilities.h>

#include "Trips.h"
#include "features/trips/data/mappers/TripMapper.h"

namespace tripsplit::trips {

SqliteTripRepository::SqliteTripRepository(std::string dbClientName) : dbClientName_(std::move(dbClientName)) {}

drogon::Task<Trip> SqliteTripRepository::create(NewTrip newTrip) {
    Trip trip{
        .id = drogon::utils::getUuid(),
        .name = std::move(newTrip.name),
        .destination = std::move(newTrip.destination),
        .startDate = newTrip.startDate,
        .endDate = newTrip.endDate,
        .createdAt = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()),
    };

    drogon::orm::CoroMapper<drogon_model::sqlite3::Trips> mapper(dbClient());
    co_await mapper.insert(TripMapper::toModel(trip));
    co_return trip;
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteTripRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::trips
