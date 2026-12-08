#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include <drogon/utils/coroutine.h>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::trips {

class TripRepository {
public:
    virtual ~TripRepository() = default;

    virtual drogon::Task<Trip> create(NewTrip newTrip) = 0;
    // Up to `limit` trips ordered by createdAt then id, both descending, starting right after `after`
    // (or at the newest trip). nextCursor is set only when more trips follow.
    virtual drogon::Task<shared::Page<Trip>> findPage(std::size_t limit, std::optional<shared::Cursor> after) = 0;
    virtual drogon::Task<std::optional<Trip>> findById(std::string tripId) = 0;
    virtual drogon::Task<std::optional<Trip>> update(std::string tripId, NewTrip changes) = 0;
    virtual drogon::Task<bool> remove(std::string tripId) = 0;
};

} // namespace tripsplit::trips
