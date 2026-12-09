#include "features/health/domain/usecases/CheckReadinessUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/DatabaseCheckSpy.h"

namespace {

using tripsplit::health::CheckReadinessUseCase;
using tripsplit::health::DatabaseCheckSpy;

// SUT Factory

struct Sut {
    std::shared_ptr<DatabaseCheckSpy> databaseCheck;
    CheckReadinessUseCase useCase;
};

Sut makeSut() {
    auto databaseCheck = std::make_shared<DatabaseCheckSpy>();

    return Sut{.databaseCheck = databaseCheck, .useCase = CheckReadinessUseCase(databaseCheck)};
}

} // namespace

// execute

DROGON_TEST(CheckReadinessIsReadyWhenDatabaseIsReachable) {
    auto sut = makeSut();

    const auto readiness = drogon::sync_wait(sut.useCase.execute());

    CHECK(readiness.isReady());
    CHECK(readiness.databaseReachable);
    CHECK(sut.databaseCheck->isReachableCallCount == 1);
}

DROGON_TEST(CheckReadinessIsNotReadyWhenDatabaseIsUnreachable) {
    auto sut = makeSut();
    sut.databaseCheck->stubbedReachable = false;

    const auto readiness = drogon::sync_wait(sut.useCase.execute());

    CHECK(!readiness.isReady());
    CHECK(!readiness.databaseReachable);
}
