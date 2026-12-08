#pragma once

#include <cstddef>
#include <cstdint>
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
    // Writes only if the trip is still at `expectedVersion` (any version when nullopt): bumps version, sets updatedAt.
    // Returns nullopt if the trip does not exist; throws shared::VersionConflictError if its version is different.
    virtual drogon::Task<std::optional<Trip>> update(std::string tripId, NewTrip changes,
                                                     std::optional<std::int64_t> expectedVersion) = 0;
    // Returns false if the trip does not exist; throws shared::VersionConflictError as update does.
    virtual drogon::Task<bool> remove(std::string tripId, std::optional<std::int64_t> expectedVersion) = 0;
};

} // namespace tripsplit::trips
