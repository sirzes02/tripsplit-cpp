#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"

namespace tripsplit::users {

class UpdateUserUseCase {
public:
    explicit UpdateUserUseCase(std::shared_ptr<UserRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to overwrite whatever is stored.
    [[nodiscard]] drogon::Task<User> execute(std::string userId, NewUser changes,
                                             std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<UserRepository> repository_;
};

} // namespace tripsplit::users
