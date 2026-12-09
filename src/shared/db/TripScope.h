#pragma once

#include <set>
#include <string>
#include <utility>

#include <drogon/orm/DbClient.h>
#include <drogon/utils/coroutine.h>

#include "shared/db/VersionedRows.h"

namespace tripsplit::shared {

// Helpers for the Sqlite*Repository classes of resources nested under a trip (participants, expenses, settlements).
// They take any DbClientPtr, so they work with dbClient() and inside a transaction alike.

// Limits lookups, updates and deletes to the rows of the trip in the URL: a row of another trip is not found. Model is
// the generated ORM class of the nested table, which has a trip_id column.
// NOLINTNEXTLINE(performance-unnecessary-value-param): false positive, tripId is moved below
template <typename Model> [[nodiscard]] ParentScope inTrip(std::string tripId) {
    return ParentScope{.column = Model::Cols::_trip_id, .value = std::move(tripId)};
}

[[nodiscard]] drogon::Task<bool> tripExists(drogon::orm::DbClientPtr client, std::string tripId);

// Throws NotFoundError("trip not found") when the trip does not exist. For writes inside a transaction; a single
// INSERT relies on its foreign key instead (AGENTS.md).
drogon::Task<> requireTrip(drogon::orm::DbClientPtr client, std::string tripId);

// Throws ValidationError(message) unless every id is a participant of the trip. The foreign keys only check that a
// participant exists in some trip, not in this one.
drogon::Task<> requireParticipantsOfTrip(drogon::orm::DbClientPtr client, std::string tripId,
                                         std::set<std::string> participantIds, std::string message);

} // namespace tripsplit::shared
