#include "features/users/domain/usecases/DeleteUserUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/UserRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/UserTestData.h"

namespace {

using tripsplit::shared::NotFoundError;
using tripsplit::shared::VersionConflictError;
using tripsplit::users::DeleteUserUseCase;
using tripsplit::users::UserRepositorySpy;
using tripsplit::users::testdata::makeUser;

} // namespace

DROGON_TEST(DeleteUserRemovesStoredUser) {
    auto repository = std::make_shared<UserRepositorySpy>();
    repository->stubbedUsers = {makeUser("user-1")};
    const DeleteUserUseCase useCase(repository);

    CHECK_NOTHROW(drogon::sync_wait(useCase.execute("user-1", 1)));
    CHECK(repository->stubbedUsers.empty());
    CHECK(repository->lastRemoveExpectedVersion == 1);
}

DROGON_TEST(DeleteUserThrowsNotFoundForUnknownId) {
    auto repository = std::make_shared<UserRepositorySpy>();
    const DeleteUserUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute("missing", std::nullopt)), NotFoundError);
}

DROGON_TEST(DeleteUserPropagatesVersionConflict) {
    auto repository = std::make_shared<UserRepositorySpy>();
    repository->stubbedUsers = {makeUser("user-1")};
    const DeleteUserUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute("user-1", 3)), VersionConflictError);
    CHECK(repository->stubbedUsers.size() == 1);
}
