#include "features/trips/data/repositories/SqliteTripRepository.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>

#include "Trips.h"
#include "features/trips/data/mappers/TripMapper.h"
#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "shared/db/KeysetPage.h"
#include "shared/db/VersionedRows.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::trips {

namespace {

using Trips = drogon_model::sqlite3::Trips;

// Starts the messages of version conflicts: "trip was changed by someone else: ..."
constexpr auto kEntityName = "trip";

} // namespace

SqliteTripRepository::SqliteTripRepository(std::shared_ptr<const shared::Clock> clock,
                                           std::shared_ptr<shared::IdGenerator> idGenerator, std::string dbClientName)
    : clock_(std::move(clock)), idGenerator_(std::move(idGenerator)), dbClientName_(std::move(dbClientName)) {}

drogon::Task<Trip> SqliteTripRepository::create(NewTrip newTrip) {
    const auto now = clock_->now();
    const Trip trip{
        .id = idGenerator_->newId(),
        .name = std::move(newTrip.name),
        .destination = std::move(newTrip.destination),
        .startDate = newTrip.startDate,
        .endDate = newTrip.endDate,
        .createdAt = now,
        .updatedAt = now,
        .version = 1,
    };

    drogon::orm::CoroMapper<Trips> mapper(dbClient());
    co_await mapper.insert(TripMapper::toModel(trip));
    co_return trip;
}

drogon::Task<shared::Page<Trip>> SqliteTripRepository::findPage(std::size_t limit,
                                                                std::optional<shared::Cursor> after) {
    co_return co_await shared::findKeysetPage<Trips>(dbClient(), limit, std::move(after), TripMapper::toDomain);
}

drogon::Task<std::optional<Trip>> SqliteTripRepository::findById(std::string tripId) {
    const auto model = co_await shared::findByPrimaryKeyOrNull<Trips>(dbClient(), std::move(tripId));

    if (!model) {
        co_return std::nullopt;
    }

    co_return TripMapper::toDomain(*model);
}

drogon::Task<std::optional<Trip>> SqliteTripRepository::update(std::string tripId, NewTrip changes,
                                                               std::optional<std::int64_t> expectedVersion) {
    const auto startDate = shared::formatDate(changes.startDate);
    const auto endDate = shared::formatDate(changes.endDate);
    const auto updatedAt = shared::formatTimestamp(clock_->now());
    const auto client = dbClient();

    // One statement checks the version, writes and returns the stored row (RETURNING, SQLite 3.35+): two clients cannot
    // both update from the same version, and the response is exactly what was written. NULL matches any version.
    const auto result = co_await client->execSqlCoro(
        "UPDATE trips SET name = ?, destination = ?, start_date = ?, end_date = ?, updated_at = ?, "
        "version = version + 1 WHERE id = ? AND (? IS NULL OR version = ?) RETURNING *",
        changes.name, changes.destination, startDate, endDate, updatedAt, tripId, expectedVersion, expectedVersion);

    if (result.empty()) {
        co_await shared::throwIfVersionConflict<Trips>(client, std::move(tripId), expectedVersion, kEntityName);
        co_return std::nullopt;
    }

    co_return TripMapper::toDomain(Trips(result[0]));
}

drogon::Task<bool> SqliteTripRepository::remove(std::string tripId, std::optional<std::int64_t> expectedVersion) {
    co_return co_await shared::deleteVersioned<Trips>(dbClient(), std::move(tripId), expectedVersion, kEntityName);
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteTripRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::trips
