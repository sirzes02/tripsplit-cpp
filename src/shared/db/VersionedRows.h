#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>
#include <drogon/utils/coroutine.h>

#include "shared/errors/VersionConflictError.h"

namespace tripsplit::shared {

// Row helpers shared by the Sqlite*Repository classes. Model is a generated ORM class (models/); its tableName and
// primaryKeyName are the only names put into SQL text, never anything from a request.

// The row with this primary key, or nullopt when there is none.
template <typename Model>
drogon::Task<std::optional<Model>> findByPrimaryKeyOrNull(drogon::orm::DbClientPtr client,
                                                          typename Model::PrimaryKeyType key) {
    drogon::orm::CoroMapper<Model> mapper(client);

    try {
        co_return co_await mapper.findByPrimaryKey(key);
    } catch (const drogon::orm::UnexpectedRows&) {
        // findByPrimaryKey throws when no row matches: for a lookup that is a normal outcome, not an error
        co_return std::nullopt;
    }
}

// Optimistic concurrency (docs/adr/0008): call after a versioned write that matched no row. The row either does not
// exist (returns, the caller reports not found) or exists with another version (throws VersionConflictError).
// entityName starts the message for the client: "trip" -> "trip was changed by someone else: ...".
template <typename Model>
drogon::Task<> throwIfVersionConflict(drogon::orm::DbClientPtr client, typename Model::PrimaryKeyType key,
                                      std::optional<std::int64_t> expectedVersion, std::string entityName) {
    if (expectedVersion && (co_await findByPrimaryKeyOrNull<Model>(client, std::move(key))).has_value()) {
        throw VersionConflictError(entityName + " was changed by someone else: get it again and retry");
    }
}

// Deletes the row only if it is still at expectedVersion (any version when nullopt), checked in the same statement.
// Returns false if the row does not exist; throws VersionConflictError if it exists with another version.
template <typename Model>
drogon::Task<bool> deleteVersioned(drogon::orm::DbClientPtr client, typename Model::PrimaryKeyType key,
                                   std::optional<std::int64_t> expectedVersion, std::string entityName) {
    // A NULL expectedVersion matches any version
    const std::string sql =
        "DELETE FROM " + Model::tableName + " WHERE " + Model::primaryKeyName + " = ? AND (? IS NULL OR version = ?)";
    const auto result = co_await client->execSqlCoro(sql, key, expectedVersion, expectedVersion);

    if (result.affectedRows() == 0) {
        co_await throwIfVersionConflict<Model>(client, std::move(key), expectedVersion, std::move(entityName));
        co_return false;
    }

    co_return true;
}

} // namespace tripsplit::shared
