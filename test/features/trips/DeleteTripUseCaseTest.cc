#include "features/trips/domain/usecases/DeleteTripUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/TripRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::NotFoundError;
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
    return Sut{repository, DeleteTripUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(DeleteTripRemovesExistingTrip) {
    auto sut = makeSut();
    sut.repository->stubbedTrips = {makeTrip("trip-1")};

    CHECK_NOTHROW(drogon::sync_wait(sut.useCase.execute("trip-1")));
    CHECK(sut.repository->removeCallCount == 1);
    CHECK(sut.repository->lastRemovedTripId == "trip-1");
    CHECK(sut.repository->stubbedTrips.empty());
}

DROGON_TEST(DeleteTripThrowsNotFoundWhenTripDoesNotExist) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing")), NotFoundError);
}
