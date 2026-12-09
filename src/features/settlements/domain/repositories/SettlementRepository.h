#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <drogon/utils/coroutine.h>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::settlements {

// Every settlement belongs to a trip: each method takes the tripId of the URL, and a settlement of another trip is
// treated as one that does not exist.
class SettlementRepository {
public:
    virtual ~SettlementRepository() = default;

    // Throws shared::NotFoundError if the trip does not exist and shared::ValidationError if either participant is not
    // a participant of the trip.
    virtual drogon::Task<Settlement> create(std::string tripId, NewSettlement newSettlement) = 0;
    virtual drogon::Task<bool> tripExists(std::string tripId) = 0;
    // Up to `limit` settlements of the trip ordered by createdAt then id, both descending, starting right after
    // `after` (or at the newest one). nextCursor is set only when more settlements follow.
    virtual drogon::Task<shared::Page<Settlement>> findPage(std::string tripId, std::size_t limit,
                                                            std::optional<shared::Cursor> after) = 0;
    virtual drogon::Task<std::optional<Settlement>> findById(std::string tripId, std::string settlementId) = 0;
    // Replaces the settlement only if it is still at `expectedVersion` (any version when nullopt): bumps version, sets
    // updatedAt. Returns nullopt if the settlement does not exist in the trip; throws shared::VersionConflictError if
    // its version is different and shared::ValidationError as create does.
    virtual drogon::Task<std::optional<Settlement>> update(std::string tripId, std::string settlementId,
                                                           NewSettlement changes,
                                                           std::optional<std::int64_t> expectedVersion) = 0;
    // Returns false if the settlement does not exist in the trip; throws shared::VersionConflictError as update does.
    virtual drogon::Task<bool> remove(std::string tripId, std::string settlementId,
                                      std::optional<std::int64_t> expectedVersion) = 0;
};

} // namespace tripsplit::settlements
