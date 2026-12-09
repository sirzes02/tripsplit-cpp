#include "features/settlements/domain/usecases/UpdateSettlementUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/SettlementRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/SettlementTestData.h"

namespace {

using tripsplit::settlements::NewSettlement;
using tripsplit::settlements::SettlementRepositorySpy;
using tripsplit::settlements::UpdateSettlementUseCase;
using tripsplit::settlements::testdata::kAnaId;
using tripsplit::settlements::testdata::kLuisId;
using tripsplit::settlements::testdata::kTripId;
using tripsplit::settlements::testdata::makeNewSettlement;
using tripsplit::settlements::testdata::makeSettlement;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;
using tripsplit::shared::VersionConflictError;

// SUT Factory

struct Sut {
    std::shared_ptr<SettlementRepositorySpy> repository;
    UpdateSettlementUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    repository->stubbedItems = {makeSettlement("settlement-1")};

    return Sut{.repository = repository, .useCase = UpdateSettlementUseCase(repository)};
}

// Ana paid Luis 30.00 USD, with no note
NewSettlement makeChanges() {
    auto changes = makeNewSettlement();
    changes.fromParticipantId = kAnaId;
    changes.toParticipantId = kLuisId;
    changes.amountCents = 3000;
    changes.currencyCode = "usd";
    changes.note = " ";
    return changes;
}

} // namespace

// execute

DROGON_TEST(UpdateSettlementReturnsUpdatedSettlement) {
    auto sut = makeSut();

    const auto settlement = drogon::sync_wait(sut.useCase.execute(kTripId, "settlement-1", makeChanges(), 1));

    CHECK(settlement.id == "settlement-1");
    CHECK(settlement.fromParticipantId == kAnaId);
    CHECK(settlement.toParticipantId == kLuisId);
    CHECK(settlement.amountCents == 3000);
    CHECK(settlement.currencyCode == "USD");
    CHECK(!settlement.note.has_value());
    CHECK(settlement.version == 2);
    CHECK(sut.repository->lastUpdateExpectedVersion == 1);
}

DROGON_TEST(UpdateSettlementThrowsNotFoundForUnknownId) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "missing", makeChanges(), std::nullopt)),
                    NotFoundError);
}

DROGON_TEST(UpdateSettlementRejectsInvalidChangesWithoutCallingRepository) {
    auto sut = makeSut();
    auto changes = makeChanges();
    changes.amountCents = 0;

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "settlement-1", changes, std::nullopt)),
                    ValidationError);
    CHECK(sut.repository->updateCallCount == 0);
}

DROGON_TEST(UpdateSettlementPropagatesVersionConflict) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "settlement-1", makeChanges(), 7)),
                    VersionConflictError);
}
