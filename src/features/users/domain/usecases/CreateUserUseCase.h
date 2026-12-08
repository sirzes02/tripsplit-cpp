#pragma once

#include <memory>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"

namespace tripsplit::users {

class CreateUserUseCase {
public:
    explicit CreateUserUseCase(std::shared_ptr<UserRepository> repository);

    [[nodiscard]] drogon::Task<User> execute(NewUser newUser) const;

private:
    std::shared_ptr<UserRepository> repository_;
};

} // namespace tripsplit::users
