#include "features/users/data/repositories/SqliteUserRepository.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/Criteria.h>
#include <drogon/orm/Exception.h>
#include <drogon/utils/Utilities.h>

#include "Users.h"
#include "features/users/data/mappers/UserMapper.h"
#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/Clock.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::users {

namespace {

// How SQLite reports a write that breaks the UNIQUE constraint on users.email
constexpr std::string_view kEmailTakenMessage = "UNIQUE constraint failed: users.email";

// Turns the database error into a domain error; any other database error is left for the caller to rethrow.
void throwIfEmailTaken(const drogon::orm::DrogonDbException& error) {
    if (std::string_view(error.base().what()).find(kEmailTakenMessage) != std::string_view::npos) {
        throw shared::ConflictError("email is already used by another user");
    }
}

} // namespace

SqliteUserRepository::SqliteUserRepository(std::shared_ptr<const shared::Clock> clock, std::string dbClientName)
    : clock_(std::move(clock)), dbClientName_(std::move(dbClientName)) {}

drogon::Task<User> SqliteUserRepository::create(NewUser newUser) {
    User user{
        .id = drogon::utils::getUuid(),
        .name = std::move(newUser.name),
        .email = std::move(newUser.email),
        .createdAt = clock_->now(),
    };
    user.updatedAt = user.createdAt;
    user.version = 1;

    drogon::orm::CoroMapper<drogon_model::sqlite3::Users> mapper(dbClient());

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
    using drogon::orm::CompareOperator;
    using drogon::orm::Criteria;
    using Users = drogon_model::sqlite3::Users;

    drogon::orm::CoroMapper<Users> mapper(dbClient());
    // Newest first; the id breaks ties between users created in the same second, so the order is total
    mapper.orderBy(Users::Cols::_created_at, drogon::orm::SortOrder::DESC);
    mapper.orderBy(Users::Cols::_id, drogon::orm::SortOrder::DESC);
    mapper.limit(limit + 1); // one extra row tells whether there is a next page

    std::vector<Users> models;

    if (after) {
        // Keyset pagination: the rows that come after the cursor in (created_at DESC, id DESC) order
        const std::string createdAt = shared::formatTimestamp(after->createdAt);
        const Criteria afterCursor = Criteria(Users::Cols::_created_at, CompareOperator::LT, createdAt) ||
                                     Criteria(Users::Cols::_created_at, CompareOperator::EQ, createdAt) &&
                                         Criteria(Users::Cols::_id, CompareOperator::LT, after->id);
        models = co_await mapper.findBy(afterCursor);
    } else {
        models = co_await mapper.findAll();
    }

    const bool hasNextPage = models.size() > limit;

    if (hasNextPage) {
        models.erase(models.begin() + static_cast<std::ptrdiff_t>(limit), models.end());
    }

    shared::Page<User> page;
    page.items.reserve(models.size());
    std::ranges::transform(models, std::back_inserter(page.items), UserMapper::toDomain);

    if (hasNextPage) {
        page.nextCursor = shared::Cursor{.createdAt = page.items.back().createdAt, .id = page.items.back().id};
    }

    co_return page;
}

drogon::Task<std::optional<User>> SqliteUserRepository::findById(std::string userId) {
    drogon::orm::CoroMapper<drogon_model::sqlite3::Users> mapper(dbClient());

    try {
        const auto model = co_await mapper.findByPrimaryKey(userId);

        co_return UserMapper::toDomain(model);
    } catch (const drogon::orm::UnexpectedRows&) {
        // findByPrimaryKey throws when no row matches: for a lookup that is a normal outcome, not an error
        co_return std::nullopt;
    }
}

drogon::Task<std::optional<User>> SqliteUserRepository::update(std::string userId, NewUser changes,
                                                               std::optional<std::int64_t> expectedVersion) {
    const auto updatedAt = shared::formatTimestamp(clock_->now());
    const auto client = dbClient();

    try {
        // One statement checks the version and writes, so two clients cannot both update from the same version
        const auto result =
            expectedVersion
                ? co_await client->execSqlCoro("UPDATE users SET name = ?, email = ?, updated_at = ?, "
                                               "version = version + 1 WHERE id = ? AND version = ?",
                                               changes.name, changes.email, updatedAt, userId, *expectedVersion)
                : co_await client->execSqlCoro("UPDATE users SET name = ?, email = ?, updated_at = ?, "
                                               "version = version + 1 WHERE id = ?",
                                               changes.name, changes.email, updatedAt, userId);

        if (result.affectedRows() == 0) {
            co_await throwIfVersionConflict(userId, expectedVersion);
            co_return std::nullopt;
        }
    } catch (const drogon::orm::DrogonDbException& error) {
        throwIfEmailTaken(error);
        throw;
    }

    co_return co_await findById(std::move(userId));
}

drogon::Task<bool> SqliteUserRepository::remove(std::string userId, std::optional<std::int64_t> expectedVersion) {
    const auto client = dbClient();
    const auto result = expectedVersion ? co_await client->execSqlCoro("DELETE FROM users WHERE id = ? AND version = ?",
                                                                       userId, *expectedVersion)
                                        : co_await client->execSqlCoro("DELETE FROM users WHERE id = ?", userId);

    if (result.affectedRows() == 0) {
        co_await throwIfVersionConflict(std::move(userId), expectedVersion);
        co_return false;
    }

    co_return true;
}

// After a write that matched no row: the user either does not exist, or exists with another version.
drogon::Task<> SqliteUserRepository::throwIfVersionConflict(std::string userId,
                                                            std::optional<std::int64_t> expectedVersion) {
    if (expectedVersion && (co_await findById(std::move(userId))).has_value()) {
        throw shared::VersionConflictError("user was changed by someone else: get it again and retry");
    }
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteUserRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::users
