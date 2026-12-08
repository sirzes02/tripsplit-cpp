#include "features/users/domain/usecases/CreateUserUseCase.h"

#include <memory>
#include <utility>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"
#include "features/users/domain/validators/UserValidator.h"

namespace tripsplit::users {

CreateUserUseCase::CreateUserUseCase(std::shared_ptr<UserRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<User> CreateUserUseCase::execute(NewUser newUser) const {
    NewUser user = UserValidator::validate(std::move(newUser));

    co_return co_await repository_->create(std::move(user));
}

} // namespace tripsplit::users
