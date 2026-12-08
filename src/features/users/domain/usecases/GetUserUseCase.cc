#include "features/users/domain/usecases/GetUserUseCase.h"

#include <memory>
#include <string>
#include <utility>

#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::users {

GetUserUseCase::GetUserUseCase(std::shared_ptr<UserRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<User> GetUserUseCase::execute(std::string userId) const {
    auto user = co_await repository_->findById(std::move(userId));

    if (!user) {
        throw shared::NotFoundError("user not found");
    }

    co_return std::move(*user);
}

} // namespace tripsplit::users
