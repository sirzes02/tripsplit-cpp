#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/Clock.h"
#include <Users.h>

namespace tripsplit::users {

class SqliteUserRepository final : public UserRepository {
public:
    // The clock sets createdAt and updatedAt; the DB client is looked up by name on each call.
    explicit SqliteUserRepository(std::shared_ptr<const shared::Clock> clock, std::string dbClientName = "default");

    drogon::Task<User> create(NewUser newUser) override;
    drogon::Task<shared::Page<User>> findPage(std::size_t limit, std::optional<shared::Cursor> after) override;
    drogon::Task<std::optional<User>> findById(std::string userId) override;
    drogon::Task<std::optional<User>> update(std::string userId, NewUser changes,
                                             std::optional<std::int64_t> expectedVersion) override;
    drogon::Task<bool> remove(std::string userId, std::optional<std::int64_t> expectedVersion) override;

private:
    [[nodiscard]] drogon::orm::DbClientPtr dbClient() const;
    drogon::Task<> throwIfVersionConflict(std::string userId, std::optional<std::int64_t> expectedVersion);

    std::shared_ptr<const shared::Clock> clock_;
    std::string dbClientName_;
};

} // namespace tripsplit::users
