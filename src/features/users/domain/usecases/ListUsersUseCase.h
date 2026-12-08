#pragma once

#include <memory>

#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"
#include "shared/pagination/Page.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::users {

class ListUsersUseCase {
public:
    explicit ListUsersUseCase(std::shared_ptr<UserRepository> repository);

    // Throws shared::ValidationError when the requested limit is out of range (see PageRequest).
    [[nodiscard]] drogon::Task<shared::Page<User>> execute(shared::PageRequest request) const;

private:
    std::shared_ptr<UserRepository> repository_;
};

} // namespace tripsplit::users
