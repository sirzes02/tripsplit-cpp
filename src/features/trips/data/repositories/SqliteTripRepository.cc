#include "features/trips/data/repositories/SqliteTripRepository.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/Criteria.h>
#include <drogon/utils/Utilities.h>

#include "Trips.h"
#include "features/trips/data/mappers/TripMapper.h"
#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/DateFormat.h"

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

drogon::Task<shared::Page<Trip>> SqliteTripRepository::findPage(std::size_t limit,
                                                                std::optional<shared::Cursor> after) {
    using drogon::orm::CompareOperator;
    using drogon::orm::Criteria;
    using Trips = drogon_model::sqlite3::Trips;

    drogon::orm::CoroMapper<Trips> mapper(dbClient());
    // Newest first; the id breaks ties between trips created in the same second, so the order is total
    mapper.orderBy(Trips::Cols::_created_at, drogon::orm::SortOrder::DESC);
    mapper.orderBy(Trips::Cols::_id, drogon::orm::SortOrder::DESC);
    mapper.limit(limit + 1); // one extra row tells whether there is a next page

    std::vector<Trips> models;

    if (after) {
        // Keyset pagination: the rows that come after the cursor in (created_at DESC, id DESC) order.
        // Timestamps are stored as "YYYY-MM-DDTHH:MM:SSZ", so comparing the text compares the instants.
        const std::string createdAt = shared::formatTimestamp(after->createdAt);
        const Criteria afterCursor = Criteria(Trips::Cols::_created_at, CompareOperator::LT, createdAt) ||
                                     (Criteria(Trips::Cols::_created_at, CompareOperator::EQ, createdAt) &&
                                      Criteria(Trips::Cols::_id, CompareOperator::LT, after->id));
        models = co_await mapper.findBy(afterCursor);
    } else {
        models = co_await mapper.findAll();
    }

    const bool hasNextPage = models.size() > limit;

    if (hasNextPage) {
        models.erase(models.begin() + static_cast<std::ptrdiff_t>(limit), models.end());
    }

    shared::Page<Trip> page;
    page.items.reserve(models.size());
    std::ranges::transform(models, std::back_inserter(page.items), TripMapper::toDomain);

    if (hasNextPage) {
        page.nextCursor = shared::Cursor{.createdAt = page.items.back().createdAt, .id = page.items.back().id};
    }

    co_return page;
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
