#include "features/settlements/domain/usecases/GetSettlementUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/SettlementRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "support/SettlementTestData.h"

namespace {

using tripsplit::settlements::GetSettlementUseCase;
using tripsplit::settlements::SettlementRepositorySpy;
using tripsplit::settlements::testdata::kTripId;
using tripsplit::settlements::testdata::makeSettlement;
using tripsplit::shared::NotFoundError;

} // namespace

DROGON_TEST(GetSettlementReturnsStoredSettlement) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    repository->stubbedSettlements = {makeSettlement("settlement-1")};
    const GetSettlementUseCase useCase(repository);

    const auto settlement = drogon::sync_wait(useCase.execute(kTripId, "settlement-1"));

    CHECK(settlement.id == "settlement-1");
    CHECK(settlement.note == "Dinner");
    CHECK(repository->lastFoundSettlementId == "settlement-1");
}

DROGON_TEST(GetSettlementThrowsNotFoundForUnknownId) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    const GetSettlementUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "missing")), NotFoundError);
}

DROGON_TEST(GetSettlementThrowsNotFoundForSettlementOfAnotherTrip) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    repository->stubbedSettlements = {makeSettlement("settlement-1", "trip-2")};
    const GetSettlementUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "settlement-1")), NotFoundError);
}
