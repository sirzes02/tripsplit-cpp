#include "features/users/domain/usecases/UpdateUserUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/UserRepositorySpy.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/UserTestData.h"

namespace {

using tripsplit::shared::ConflictError;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;
using tripsplit::shared::VersionConflictError;
using tripsplit::users::UpdateUserUseCase;
using tripsplit::users::UserRepositorySpy;
using tripsplit::users::testdata::makeNewUser;
using tripsplit::users::testdata::makeUser;

// SUT Factory

struct Sut {
    std::shared_ptr<UserRepositorySpy> repository;
    UpdateUserUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<UserRepositorySpy>();
    repository->stubbedUsers = {makeUser("user-1", "ana@example.com"), makeUser("user-2", "luis@example.com")};

    return Sut{repository, UpdateUserUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(UpdateUserReturnsUpdatedUser) {
    auto sut = makeSut();

    const auto user = drogon::sync_wait(sut.useCase.execute("user-1", makeNewUser("Ana.New@Example.com"), 1));

    CHECK(user.id == "user-1");
    CHECK(user.email == "ana.new@example.com");
    CHECK(user.version == 2);
    CHECK(sut.repository->lastUpdateExpectedVersion == 1);
}

DROGON_TEST(UpdateUserKeepsOwnEmail) {
    auto sut = makeSut();

    CHECK_NOTHROW(drogon::sync_wait(sut.useCase.execute("user-1", makeNewUser("ana@example.com"), std::nullopt)));
}

DROGON_TEST(UpdateUserThrowsNotFoundForUnknownId) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing", makeNewUser(), std::nullopt)), NotFoundError);
}

DROGON_TEST(UpdateUserRejectsInvalidChangesWithoutCallingRepository) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("user-1", makeNewUser("not-an-email"), std::nullopt)),
                    ValidationError);
    CHECK(sut.repository->updateCallCount == 0);
}

DROGON_TEST(UpdateUserPropagatesVersionConflict) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("user-1", makeNewUser(), 7)), VersionConflictError);
}

DROGON_TEST(UpdateUserPropagatesEmailTakenByAnotherUser) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("user-1", makeNewUser("luis@example.com"), std::nullopt)),
                    ConflictError);
}
