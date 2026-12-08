#include "features/users/domain/usecases/GetUserUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/UserRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "support/UserTestData.h"

namespace {

using tripsplit::shared::NotFoundError;
using tripsplit::users::GetUserUseCase;
using tripsplit::users::UserRepositorySpy;
using tripsplit::users::testdata::makeUser;

} // namespace

DROGON_TEST(GetUserReturnsStoredUser) {
    auto repository = std::make_shared<UserRepositorySpy>();
    repository->stubbedUsers = {makeUser("user-1")};
    const GetUserUseCase useCase(repository);

    const auto user = drogon::sync_wait(useCase.execute("user-1"));

    CHECK(user.id == "user-1");
    CHECK(repository->lastFoundUserId == "user-1");
}

DROGON_TEST(GetUserThrowsNotFoundForUnknownId) {
    auto repository = std::make_shared<UserRepositorySpy>();
    const GetUserUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute("missing")), NotFoundError);
}
