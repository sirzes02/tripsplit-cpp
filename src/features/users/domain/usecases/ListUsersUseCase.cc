#include "features/users/domain/usecases/ListUsersUseCase.h"

#include <memory>
#include <utility>

#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"
#include "shared/pagination/Page.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::users {

ListUsersUseCase::ListUsersUseCase(std::shared_ptr<UserRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<shared::Page<User>> ListUsersUseCase::execute(shared::PageRequest request) const {
    const auto limit = request.resolvedLimit();

    co_return co_await repository_->findPage(limit, std::move(request.after));
}

} // namespace tripsplit::users
