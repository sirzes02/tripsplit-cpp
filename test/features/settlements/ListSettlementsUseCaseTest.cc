#include "features/settlements/domain/usecases/ListSettlementsUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/SettlementRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "support/SettlementTestData.h"

namespace {

using tripsplit::settlements::ListSettlementsUseCase;
using tripsplit::settlements::SettlementRepositorySpy;
using tripsplit::settlements::testdata::kTripId;
using tripsplit::settlements::testdata::makeSettlement;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::PageRequest;
using tripsplit::shared::ValidationError;

} // namespace

DROGON_TEST(ListSettlementsReturnsPageOfTheTrip) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    repository->stubbedPage.items = {makeSettlement("settlement-1"), makeSettlement("settlement-2")};
    const ListSettlementsUseCase useCase(repository);

    const auto page = drogon::sync_wait(useCase.execute(kTripId, PageRequest{}));

    CHECK(page.items.size() == 2);
    CHECK(repository->findPageCallCount == 1);
    CHECK(repository->lastPageTripId == kTripId);
    CHECK(repository->lastPageLimit.has_value());
}

DROGON_TEST(ListSettlementsThrowsNotFoundForUnknownTrip) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    const ListSettlementsUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute("missing-trip", PageRequest{})), NotFoundError);
    CHECK(repository->findPageCallCount == 0);
}

DROGON_TEST(ListSettlementsRejectsInvalidLimitWithoutCallingRepository) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    const ListSettlementsUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, PageRequest{.limit = 0, .after = std::nullopt})),
                    ValidationError);
    CHECK(repository->tripExistsCallCount == 0);
}
