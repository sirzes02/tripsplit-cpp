#include "features/trips/domain/usecases/UpdateTripUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/TripRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;
using tripsplit::trips::TripRepositorySpy;
using tripsplit::trips::UpdateTripUseCase;
using tripsplit::trips::testdata::date;
using tripsplit::trips::testdata::makeNewTrip;
using tripsplit::trips::testdata::makeTrip;

// SUT Factory

struct Sut {
    std::shared_ptr<TripRepositorySpy> repository;
    UpdateTripUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<TripRepositorySpy>();
    return Sut{repository, UpdateTripUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(UpdateTripReturnsUpdatedTrip) {
    auto sut = makeSut();
    sut.repository->stubbedTrips = {makeTrip("trip-1")};
    auto changes = makeNewTrip();
    changes.name = "Santa Marta";

    const auto trip = drogon::sync_wait(sut.useCase.execute("trip-1", changes));

    CHECK(trip.id == "trip-1");
    CHECK(trip.name == "Santa Marta");
    CHECK(sut.repository->updateCallCount == 1);
    CHECK(sut.repository->lastUpdatedTripId == "trip-1");
}

DROGON_TEST(UpdateTripThrowsNotFoundWhenTripDoesNotExist) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing", makeNewTrip())), NotFoundError);
}

DROGON_TEST(UpdateTripRejectsInvalidChangesBeforeCallingRepository) {
    auto sut = makeSut();
    sut.repository->stubbedTrips = {makeTrip("trip-1")};
    auto changes = makeNewTrip();
    changes.endDate = date(2027, 1, 5);

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("trip-1", changes)), ValidationError);
    CHECK(sut.repository->updateCallCount == 0);
}
