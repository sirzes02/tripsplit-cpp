#include "features/trips/domain/usecases/UpdateTripUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/TripRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;
using tripsplit::shared::VersionConflictError;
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
    return Sut{.repository = repository, .useCase = UpdateTripUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(UpdateTripReturnsUpdatedTrip) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1")};
    auto changes = makeNewTrip();
    changes.name = "Santa Marta";

    const auto trip = drogon::sync_wait(sut.useCase.execute("trip-1", changes, std::nullopt));

    CHECK(trip.id == "trip-1");
    CHECK(trip.name == "Santa Marta");
    CHECK(sut.repository->updateCallCount == 1);
    CHECK(sut.repository->lastUpdatedId == "trip-1");
}

DROGON_TEST(UpdateTripThrowsNotFoundWhenTripDoesNotExist) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing", makeNewTrip(), std::nullopt)), NotFoundError);
}

DROGON_TEST(UpdateTripRejectsInvalidChangesBeforeCallingRepository) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1")};
    auto changes = makeNewTrip();
    changes.endDate = date(2027, 1, 5);

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("trip-1", changes, std::nullopt)), ValidationError);
    CHECK(sut.repository->updateCallCount == 0);
}

DROGON_TEST(UpdateTripPassesExpectedVersionToRepository) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1")};

    const auto trip = drogon::sync_wait(sut.useCase.execute("trip-1", makeNewTrip(), 1));

    CHECK(sut.repository->lastUpdateExpectedVersion == 1);
    CHECK(trip.version == 2);
}

DROGON_TEST(UpdateTripPropagatesVersionConflict) {
    auto sut = makeSut();
    sut.repository->stubbedItems = {makeTrip("trip-1")};

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("trip-1", makeNewTrip(), 5)), VersionConflictError);
    CHECK(sut.repository->stubbedItems.front().version == 1);
}
