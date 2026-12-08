#pragma once

#include <memory>

#include "features/users/domain/repositories/UserRepository.h"
#include "features/users/domain/usecases/CreateUserUseCase.h"
#include "features/users/domain/usecases/DeleteUserUseCase.h"
#include "features/users/domain/usecases/GetUserUseCase.h"
#include "features/users/domain/usecases/ListUsersUseCase.h"
#include "features/users/domain/usecases/UpdateUserUseCase.h"

namespace tripsplit::users {

// The use cases of the users feature, all built on one repository. AppDependencies builds it once and UsersController
// receives it whole, so a new use case does not grow every constructor in between.
struct UserUseCases {
    explicit UserUseCases(const std::shared_ptr<UserRepository>& repository)
        : create(repository), list(repository), get(repository), update(repository), remove(repository) {}

    CreateUserUseCase create;
    ListUsersUseCase list;
    GetUserUseCase get;
    UpdateUserUseCase update;
    DeleteUserUseCase remove;
};

} // namespace tripsplit::users
