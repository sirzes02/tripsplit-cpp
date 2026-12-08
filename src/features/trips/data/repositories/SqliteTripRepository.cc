#include "features/trips/data/repositories/SqliteTripRepository.h"

#include <algorithm>
#include <chrono>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/utils/Utilities.h>

#include "Trips.h"
#include "features/trips/data/mappers/TripMapper.h"
#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"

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

drogon::Task<std::vector<Trip>> SqliteTripRepository::findAll() {
    drogon::orm::CoroMapper<drogon_model::sqlite3::Trips> mapper(dbClient());
    mapper.orderBy(drogon_model::sqlite3::Trips::Cols::_created_at, drogon::orm::SortOrder::DESC);
    const auto models = co_await mapper.findAll();

    std::vector<Trip> trips;
    trips.reserve(models.size());
    std::ranges::transform(models, std::back_inserter(trips), TripMapper::toDomain);

    co_return trips;
}

drogon::Task<std::optional<Trip>> SqliteTripRepository::findById(std::string tripId) {
    drogon::orm::CoroMapper<drogon_model::sqlite3::Trips> mapper(dbClient());

    try {
        const auto model = co_await mapper.findByPrimaryKey(tripId);
        co_return TripMapper::toDomain(model);
    } catch (const drogon::orm::UnexpectedRows&) {
        // findByPrimaryKey throws when no row matches: for a lookup that is a normal outcome, not an error
        co_return std::nullopt;
    }
}

drogon::Task<std::optional<Trip>> SqliteTripRepository::update(std::string tripId, NewTrip changes) {
    auto existing = co_await findById(std::move(tripId));

    if (!existing) {
        co_return std::nullopt;
    }

    // Keep id and createdAt; replace the editable fields
    Trip trip = std::move(*existing);
    trip.name = std::move(changes.name);
    trip.destination = std::move(changes.destination);
    trip.startDate = changes.startDate;
    trip.endDate = changes.endDate;

    drogon::orm::CoroMapper<drogon_model::sqlite3::Trips> mapper(dbClient());

    co_await mapper.update(TripMapper::toModel(trip));
    co_return trip;
}

drogon::Task<bool> SqliteTripRepository::remove(std::string tripId) {
    drogon::orm::CoroMapper<drogon_model::sqlite3::Trips> mapper(dbClient());

    const auto deletedRows = co_await mapper.deleteByPrimaryKey(tripId);
    co_return deletedRows > 0;
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteTripRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::trips
