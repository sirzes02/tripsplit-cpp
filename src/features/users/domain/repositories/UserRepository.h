#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <drogon/utils/coroutine.h>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::users {

class UserRepository {
public:
    virtual ~UserRepository() = default;

    // Throws shared::ConflictError if another user already has the email.
    virtual drogon::Task<User> create(NewUser newUser) = 0;
    // Up to `limit` users ordered by createdAt then id, both descending, starting right after `after`
    // (or at the newest user). nextCursor is set only when more users follow.
    virtual drogon::Task<shared::Page<User>> findPage(std::size_t limit, std::optional<shared::Cursor> after) = 0;
    virtual drogon::Task<std::optional<User>> findById(std::string userId) = 0;
    // Writes only if the user is still at `expectedVersion` (any version when nullopt): bumps version, sets updatedAt.
    // Returns nullopt if the user does not exist; throws shared::VersionConflictError if its version is different
    // and shared::ConflictError if another user already has the new email.
    virtual drogon::Task<std::optional<User>> update(std::string userId, NewUser changes,
                                                     std::optional<std::int64_t> expectedVersion) = 0;
    // Returns false if the user does not exist; throws shared::VersionConflictError as update does
    virtual drogon::Task<bool> remove(std::string userId, std::optional<std::int64_t> expectedVersion) = 0;
};

} // namespace tripsplit::users
