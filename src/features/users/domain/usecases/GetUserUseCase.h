#pragma once

#include <memory>
#include <string>

#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"

namespace tripsplit::users {

class GetUserUseCase {
public:
    explicit GetUserUseCase(std::shared_ptr<UserRepository> repository);

    [[nodiscard]] drogon::Task<User> execute(std::string userId) const;

private:
    std::shared_ptr<UserRepository> repository_;
};

} // namespace tripsplit::users
