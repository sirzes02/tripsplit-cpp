#include "features/users/domain/usecases/DeleteUserUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/users/domain/repositories/UserRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::users {

DeleteUserUseCase::DeleteUserUseCase(std::shared_ptr<UserRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<> DeleteUserUseCase::execute(std::string userId, std::optional<std::int64_t> expectedVersion) const {
    const bool removed = co_await repository_->remove(std::move(userId), expectedVersion);

    if (!removed) {
        throw shared::NotFoundError("user not found");
    }
}

} // namespace tripsplit::users
