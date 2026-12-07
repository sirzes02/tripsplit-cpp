#include "features/trips/domain/usecases/ListTripsUseCase.h"

#include <memory>
#include <stdexcept>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/TripRepositorySpy.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::trips::ListTripsUseCase;
using tripsplit::trips::TripRepositorySpy;
using tripsplit::trips::testdata::makeTrip;

// SUT Factory

struct Sut {
    std::shared_ptr<TripRepositorySpy> repository;
    ListTripsUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<TripRepositorySpy>();
    return Sut{repository, ListTripsUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(ListTripsReturnsRepositoryTrips) {
    auto sut = makeSut();
    sut.repository->stubbedTrips = {makeTrip("trip-1"), makeTrip("trip-2")};

    const auto trips = drogon::sync_wait(sut.useCase.execute());

    REQUIRE(trips.size() == 2);
    CHECK(trips[0].id == "trip-1");
    CHECK(trips[1].id == "trip-2");
    CHECK(sut.repository->findAllCallCount == 1);
}

DROGON_TEST(ListTripsReturnsEmptyListWhenThereAreNoTrips) {
    auto sut = makeSut();

    const auto trips = drogon::sync_wait(sut.useCase.execute());

    CHECK(trips.empty());
}

DROGON_TEST(ListTripsPropagatesRepositoryErrors) {
    auto sut = makeSut();
    sut.repository->errorToThrow = std::runtime_error("database is down");

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute()), std::runtime_error);
}
