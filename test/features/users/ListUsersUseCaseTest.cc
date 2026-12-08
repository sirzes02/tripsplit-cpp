#include "features/users/domain/usecases/ListUsersUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/UserRepositorySpy.h"
#include "support/UserTestData.h"

namespace {

using tripsplit::shared::PageRequest;
using tripsplit::users::ListUsersUseCase;
using tripsplit::users::UserRepositorySpy;
using tripsplit::users::testdata::makeUser;

} // namespace

DROGON_TEST(ListUsersReturnsPageFromRepository) {
    auto repository = std::make_shared<UserRepositorySpy>();
    repository->stubbedPage.items = {makeUser("user-1"), makeUser("user-2", "luis@example.com")};
    const ListUsersUseCase useCase(repository);

    const auto page = drogon::sync_wait(useCase.execute(PageRequest{}));

    CHECK(page.items.size() == 2);
    CHECK(repository->findPageCallCount == 1);
    CHECK(repository->lastPageLimit.has_value());
}
