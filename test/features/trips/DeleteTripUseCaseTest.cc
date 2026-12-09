#include "features/trips/domain/usecases/DeleteTripUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/TripRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::NotFoundError;
using tripsplit::shared::VersionConflictError;
using tripsplit::trips::DeleteTripUseCase;
using tripsplit::trips::TripRepositorySpy;
using tripsplit::trips::testdata::makeTrip;

// SUT Factory

struct Sut {
    std::shared_ptr<TripRepositorySpy> repository;
    DeleteTripUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<TripRepositorySpy>();
    return Sut{.repository = repository, .useCase = DeleteTripUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(DeleteTripRemovesExistingTrip) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1")};

    CHECK_NOTHROW(drogon::sync_wait(sut.useCase.execute("trip-1", std::nullopt)));
    CHECK(sut.repository->removeCallCount == 1);
    CHECK(sut.repository->lastRemovedId == "trip-1");
    CHECK(sut.repository->stubbedItems.empty());
}

DROGON_TEST(DeleteTripThrowsNotFoundWhenTripDoesNotExist) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing", std::nullopt)), NotFoundError);
}

DROGON_TEST(DeleteTripPassesExpectedVersionToRepository) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1")};

    CHECK_NOTHROW(drogon::sync_wait(sut.useCase.execute("trip-1", 1)));
    CHECK(sut.repository->lastRemoveExpectedVersion == 1);
    CHECK(sut.repository->stubbedItems.empty());
}

DROGON_TEST(DeleteTripPropagatesVersionConflict) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1")};

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("trip-1", 5)), VersionConflictError);
    CHECK(sut.repository->stubbedItems.size() == 1);
}
