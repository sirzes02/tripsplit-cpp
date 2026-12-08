#include "features/users/data/repositories/SqliteUserRepository.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/Exception.h>

#include "Users.h"
#include "features/users/data/mappers/UserMapper.h"
#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "shared/db/KeysetPage.h"
#include "shared/db/VersionedRows.h"
#include "shared/errors/ConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/Clock.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::users {

namespace {

using Users = drogon_model::sqlite3::Users;

// Starts the messages of version conflicts: "user was changed by someone else: ..."
constexpr auto kEntityName = "user";

// How SQLite reports a write that breaks the UNIQUE constraint on users.email
constexpr std::string_view kEmailTakenMessage = "UNIQUE constraint failed: users.email";

// Turns the database error into a domain error; any other database error is left for the caller to rethrow.
void throwIfEmailTaken(const drogon::orm::DrogonDbException& error) {
    if (std::string_view(error.base().what()).find(kEmailTakenMessage) != std::string_view::npos) {
        throw shared::ConflictError("email is already used by another user");
    }
}

} // namespace

SqliteUserRepository::SqliteUserRepository(std::shared_ptr<const shared::Clock> clock,
                                           std::shared_ptr<shared::IdGenerator> idGenerator, std::string dbClientName)
    : clock_(std::move(clock)), idGenerator_(std::move(idGenerator)), dbClientName_(std::move(dbClientName)) {}

drogon::Task<User> SqliteUserRepository::create(NewUser newUser) {
    const auto now = clock_->now();
    const User user{
        .id = idGenerator_->newId(),
        .name = std::move(newUser.name),
        .email = std::move(newUser.email),
        .createdAt = now,
        .updatedAt = now,
        .version = 1,
    };

    drogon::orm::CoroMapper<Users> mapper(dbClient());

    try {
        co_await mapper.insert(UserMapper::toModel(user));
    } catch (const drogon::orm::DrogonDbException& error) {
        throwIfEmailTaken(error);
        throw;
    }

    co_return user;
}

drogon::Task<shared::Page<User>> SqliteUserRepository::findPage(std::size_t limit,
                                                                std::optional<shared::Cursor> after) {
    co_return co_await shared::findKeysetPage<Users>(dbClient(), limit, std::move(after), UserMapper::toDomain);
}

drogon::Task<std::optional<User>> SqliteUserRepository::findById(std::string userId) {
    const auto model = co_await shared::findByPrimaryKeyOrNull<Users>(dbClient(), std::move(userId));

    if (!model) {
        co_return std::nullopt;
    }

    co_return UserMapper::toDomain(*model);
}

drogon::Task<std::optional<User>> SqliteUserRepository::update(std::string userId, NewUser changes,
                                                               std::optional<std::int64_t> expectedVersion) {
    const auto updatedAt = shared::formatTimestamp(clock_->now());
    const auto client = dbClient();

    try {
        // One statement checks the version, writes and returns the stored row (RETURNING, SQLite 3.35+): two clients
        // cannot both update from the same version, and the response is exactly what was written. NULL matches any
        // version.
        const auto result = co_await client->execSqlCoro(
            "UPDATE users SET name = ?, email = ?, updated_at = ?, version = version + 1 "
            "WHERE id = ? AND (? IS NULL OR version = ?) RETURNING *",
            changes.name, changes.email, updatedAt, userId, expectedVersion, expectedVersion);

        if (result.empty()) {
            co_await shared::throwIfVersionConflict<Users>(client, std::move(userId), expectedVersion, kEntityName);
            co_return std::nullopt;
        }

        co_return UserMapper::toDomain(Users(result[0]));
    } catch (const drogon::orm::DrogonDbException& error) {
        throwIfEmailTaken(error);
        throw;
    }
}

drogon::Task<bool> SqliteUserRepository::remove(std::string userId, std::optional<std::int64_t> expectedVersion) {
    co_return co_await shared::deleteVersioned<Users>(dbClient(), std::move(userId), expectedVersion, kEntityName);
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteUserRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::users
