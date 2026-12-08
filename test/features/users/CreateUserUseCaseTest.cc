#include "features/users/domain/usecases/CreateUserUseCase.h"

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/UserRepositorySpy.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/ValidationError.h"
#include "support/UserTestData.h"

namespace {

using tripsplit::shared::ConflictError;
using tripsplit::shared::ValidationError;
using tripsplit::users::CreateUserUseCase;
using tripsplit::users::UserRepositorySpy;
using tripsplit::users::testdata::makeNewUser;
using tripsplit::users::testdata::makeUser;

// SUT Factory

struct Sut {
    std::shared_ptr<UserRepositorySpy> repository;
    CreateUserUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<UserRepositorySpy>();

    return Sut{repository, CreateUserUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(CreateUserReturnsUserFromRepository) {
    auto sut = makeSut();
    const auto user = drogon::sync_wait(sut.useCase.execute(makeNewUser()));

    CHECK(user.id == "user-1");
    CHECK(user.name == "Ana");
    CHECK(user.email == "ana@example.com");
    CHECK(sut.repository->createCallCount == 1);
}

DROGON_TEST(CreateUserStoresTrimmedNameAndNormalizedEmail) {
    auto sut = makeSut();
    auto newUser = makeNewUser("  Ana.Gomez@Example.COM ");
    newUser.name = "  Ana  ";

    (void)drogon::sync_wait(sut.useCase.execute(newUser));

    REQUIRE(sut.repository->lastCreatedUser.has_value());
    CHECK(sut.repository->lastCreatedUser->name == "Ana");
    CHECK(sut.repository->lastCreatedUser->email == "ana.gomez@example.com");
}

DROGON_TEST(CreateUserRejectsBlankName) {
    auto sut = makeSut();
    auto newUser = makeNewUser();
    newUser.name = "   ";

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(newUser)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateUserRejectsNameLongerThanLimit) {
    auto sut = makeSut();
    auto newUser = makeNewUser();
    newUser.name = std::string(65, 'a');

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(newUser)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateUserRejectsInvalidEmails) {
    const std::vector<std::string> invalidEmails{"",
                                                 "   ",
                                                 "ana",
                                                 "ana@",
                                                 "@example.com",
                                                 "ana@example",
                                                 "ana@.com",
                                                 "ana@example.",
                                                 "ana@@example.com",
                                                 "ana gomez@example.com"};

    for (const auto& email : invalidEmails) {
        auto sut = makeSut();

        CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(makeNewUser(email))), ValidationError);
        CHECK(sut.repository->createCallCount == 0);
    }
}

DROGON_TEST(CreateUserPropagatesEmailConflict) {
    auto sut = makeSut();
    sut.repository->stubbedUsers = {makeUser("user-9", "ana@example.com")};

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(makeNewUser("ANA@example.com"))), ConflictError);
}

DROGON_TEST(CreateUserPropagatesRepositoryErrors) {
    auto sut = makeSut();
    sut.repository->errorToThrow = std::runtime_error("database is down");

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(makeNewUser())), std::runtime_error);
}
