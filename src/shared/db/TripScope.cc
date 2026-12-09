#include "shared/db/TripScope.h"

#include <cstdint>
#include <set>
#include <string>
#include <utility>

#include <json/value.h>

#include "Trips.h"
#include "shared/db/VersionedRows.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/json/JsonText.h"

namespace tripsplit::shared {

namespace {

using Trips = drogon_model::sqlite3::Trips;

// ["a","b"] for `IN (SELECT value FROM json_each(?))`: a list of any length in one bound parameter, no SQL built
// from request values.
std::string toJsonArray(const std::set<std::string>& values) {
    Json::Value array(Json::arrayValue);

    for (const auto& value : values) {
        array.append(value);
    }

    return toCompactJson(array);
}

} // namespace

drogon::Task<bool> tripExists(drogon::orm::DbClientPtr client, std::string tripId) {
    co_return co_await existsByPrimaryKey<Trips>(std::move(client), std::move(tripId));
}

drogon::Task<> requireTrip(drogon::orm::DbClientPtr client, std::string tripId) {
    if (!co_await tripExists(std::move(client), std::move(tripId))) {
        throw NotFoundError("trip not found");
    }
}

drogon::Task<> requireParticipantsOfTrip(drogon::orm::DbClientPtr client, std::string tripId,
                                         std::set<std::string> participantIds, std::string message) {
    const auto result = co_await client->execSqlCoro(
        "SELECT COUNT(*) AS found FROM participants WHERE trip_id = ? AND id IN (SELECT value FROM json_each(?))",
        tripId, toJsonArray(participantIds));

    if (result[0]["found"].as<std::int64_t>() != static_cast<std::int64_t>(participantIds.size())) {
        throw ValidationError(std::move(message));
    }
}

} // namespace tripsplit::shared
