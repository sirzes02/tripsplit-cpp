#include "features/trips/domain/usecases/CreateTripUseCase.h"

#include <memory>
#include <stdexcept>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "shared/errors/ValidationError.h"
#include "support/TripTestData.h"
#include "test/mocks/TripRepositorySpy.h"

namespace {

using tripsplit::shared::ValidationError;
using tripsplit::trips::CreateTripUseCase;
using tripsplit::trips::TripRepositorySpy;
using tripsplit::trips::testdata::date;
using tripsplit::trips::testdata::makeNewTrip;

// SUT Factory

struct Sut {
    std::shared_ptr<TripRepositorySpy> repository;
    CreateTripUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<TripRepositorySpy>();

    return Sut{.repository = repository, .useCase = CreateTripUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(CreateTripReturnsTripFromRepository) {
    auto sut = makeSut();
    const auto trip = drogon::sync_wait(sut.useCase.execute(makeNewTrip()));

    CHECK(trip.id == "trip-1");
    CHECK(trip.name == "Cartagena");
    CHECK(sut.repository->createCallCount == 1);
    REQUIRE(sut.repository->lastCreated.has_value());
    CHECK(sut.repository->lastCreated->destination == "Colombia");
}

DROGON_TEST(CreateTripStoresTrimmedText) {
    auto sut = makeSut();
    auto newTrip = makeNewTrip();
    newTrip.name = "  Cartagena  ";

    (void)drogon::sync_wait(sut.useCase.execute(newTrip));

    REQUIRE(sut.repository->lastCreated.has_value());
    CHECK(sut.repository->lastCreated->name == "Cartagena");
}

DROGON_TEST(CreateTripAcceptsSameDayTrip) {
    auto sut = makeSut();
    auto newTrip = makeNewTrip();
    newTrip.endDate = newTrip.startDate;

    CHECK_NOTHROW(drogon::sync_wait(sut.useCase.execute(newTrip)));
    CHECK(sut.repository->createCallCount == 1);
}

DROGON_TEST(CreateTripRejectsBlankName) {
    auto sut = makeSut();
    auto newTrip = makeNewTrip();
    newTrip.name = "   ";

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(newTrip)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateTripRejectsBlankDestination) {
    auto sut = makeSut();
    auto newTrip = makeNewTrip();
    newTrip.destination = "";

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(newTrip)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateTripRejectsEndDateBeforeStartDate) {
    auto sut = makeSut();
    auto newTrip = makeNewTrip();
    newTrip.endDate = date(2027, 1, 5);

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(newTrip)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateTripPropagatesRepositoryErrors) {
    auto sut = makeSut();
    sut.repository->errorToThrow = std::runtime_error("database is down");

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(makeNewTrip())), std::runtime_error);
    CHECK(sut.repository->createCallCount == 1);
}
