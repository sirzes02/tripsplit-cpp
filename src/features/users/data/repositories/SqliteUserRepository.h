#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <drogon/orm/DbClient.h>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/repositories/UserRepository.h"
#include "shared/ids/IdGenerator.h"
#include "shared/time/Clock.h"

namespace tripsplit::users {

class SqliteUserRepository final : public UserRepository {
public:
    // The clock sets createdAt and updatedAt, the generator the ids; the DB client is looked up by name on each call.
    SqliteUserRepository(std::shared_ptr<const shared::Clock> clock, std::shared_ptr<shared::IdGenerator> idGenerator,
                         std::string dbClientName = "default");

    drogon::Task<User> create(NewUser newUser) override;
    drogon::Task<shared::Page<User>> findPage(std::size_t limit, std::optional<shared::Cursor> after) override;
    drogon::Task<std::optional<User>> findById(std::string userId) override;
    drogon::Task<std::optional<User>> update(std::string userId, NewUser changes,
                                             std::optional<std::int64_t> expectedVersion) override;
    drogon::Task<bool> remove(std::string userId, std::optional<std::int64_t> expectedVersion) override;

private:
    [[nodiscard]] drogon::orm::DbClientPtr dbClient() const;

    std::shared_ptr<const shared::Clock> clock_;
    std::shared_ptr<shared::IdGenerator> idGenerator_;
    std::string dbClientName_;
};

} // namespace tripsplit::users
