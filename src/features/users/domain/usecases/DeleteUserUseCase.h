#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/users/domain/repositories/UserRepository.h"

namespace tripsplit::users {

class DeleteUserUseCase {
public:
    explicit DeleteUserUseCase(std::shared_ptr<UserRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to delete whatever is stored.
    [[nodiscard]] drogon::Task<> execute(std::string userId, std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<UserRepository> repository_;
};

} // namespace tripsplit::users
