#include "features/trips/domain/usecases/GetTripUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/TripRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::NotFoundError;
using tripsplit::trips::GetTripUseCase;
using tripsplit::trips::TripRepositorySpy;
using tripsplit::trips::testdata::makeTrip;

// SUT Factory

struct Sut {
    std::shared_ptr<TripRepositorySpy> repository;
    GetTripUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<TripRepositorySpy>();
    return Sut{.repository = repository, .useCase = GetTripUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(GetTripReturnsMatchingTrip) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1"), makeTrip("trip-2")};

    const auto trip = drogon::sync_wait(sut.useCase.execute("trip-2"));

    CHECK(trip.id == "trip-2");
    CHECK(sut.repository->findByIdCallCount == 1);
    CHECK(sut.repository->lastFoundId == "trip-2");
}

DROGON_TEST(GetTripThrowsNotFoundWhenTripDoesNotExist) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1")};

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing")), NotFoundError);
}
