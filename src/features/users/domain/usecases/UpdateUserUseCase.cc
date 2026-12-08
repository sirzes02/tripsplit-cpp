#include "features/users/domain/usecases/UpdateUserUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/repositories/UserRepository.h"
#include "features/users/domain/validators/UserValidator.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::users {

UpdateUserUseCase::UpdateUserUseCase(std::shared_ptr<UserRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<User> UpdateUserUseCase::execute(std::string userId, NewUser changes,
                                              std::optional<std::int64_t> expectedVersion) const {
    NewUser validChanges = UserValidator::validate(std::move(changes));
    auto user = co_await repository_->update(std::move(userId), std::move(validChanges), expectedVersion);

    if (!user) {
        throw shared::NotFoundError("user not found");
    }

    co_return std::move(*user);
}

} // namespace tripsplit::users
