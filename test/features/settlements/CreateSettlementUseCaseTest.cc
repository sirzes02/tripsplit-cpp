#include "features/settlements/domain/usecases/CreateSettlementUseCase.h"

#include <memory>
#include <stdexcept>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/SettlementRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "support/SettlementTestData.h"

namespace {

using tripsplit::settlements::CreateSettlementUseCase;
using tripsplit::settlements::SettlementRepositorySpy;
using tripsplit::settlements::testdata::kAnaId;
using tripsplit::settlements::testdata::kLuisId;
using tripsplit::settlements::testdata::kTripId;
using tripsplit::settlements::testdata::makeNewSettlement;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;

// SUT Factory

struct Sut {
    std::shared_ptr<SettlementRepositorySpy> repository;
    CreateSettlementUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<SettlementRepositorySpy>();

    return Sut{repository, CreateSettlementUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(CreateSettlementReturnsSettlementFromRepository) {
    auto sut = makeSut();
    const auto settlement = drogon::sync_wait(sut.useCase.execute(kTripId, makeNewSettlement()));

    CHECK(settlement.id == "settlement-1");
    CHECK(settlement.tripId == kTripId);
    CHECK(settlement.fromParticipantId == kLuisId);
    CHECK(settlement.toParticipantId == kAnaId);
    CHECK(settlement.amountCents == 5000);
    CHECK(sut.repository->createCallCount == 1);
    CHECK(sut.repository->lastCreateTripId == kTripId);
}

DROGON_TEST(CreateSettlementStoresNormalizedSettlement) {
    auto sut = makeSut();
    auto newSettlement = makeNewSettlement();
    newSettlement.currencyCode = "cop";
    newSettlement.note = "   ";

    (void)drogon::sync_wait(sut.useCase.execute(kTripId, newSettlement));

    REQUIRE(sut.repository->lastCreatedSettlement.has_value());
    CHECK(sut.repository->lastCreatedSettlement->currencyCode == "COP");
    CHECK(!sut.repository->lastCreatedSettlement->note.has_value());
}

DROGON_TEST(CreateSettlementRejectsInvalidSettlementWithoutCallingRepository) {
    auto sut = makeSut();
    auto newSettlement = makeNewSettlement();
    newSettlement.toParticipantId = newSettlement.fromParticipantId;

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, newSettlement)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateSettlementPropagatesUnknownTrip) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing-trip", makeNewSettlement())), NotFoundError);
}

DROGON_TEST(CreateSettlementPropagatesRepositoryErrors) {
    auto sut = makeSut();
    sut.repository->errorToThrow = std::runtime_error("database is down");

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, makeNewSettlement())), std::runtime_error);
}
