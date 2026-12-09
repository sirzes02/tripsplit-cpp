#include "features/settlements/domain/usecases/DeleteSettlementUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/SettlementRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/SettlementTestData.h"

namespace {

using tripsplit::settlements::DeleteSettlementUseCase;
using tripsplit::settlements::SettlementRepositorySpy;
using tripsplit::settlements::testdata::kTripId;
using tripsplit::settlements::testdata::makeSettlement;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::VersionConflictError;

} // namespace

DROGON_TEST(DeleteSettlementRemovesStoredSettlement) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    repository->stubbedSettlements = {makeSettlement("settlement-1")};
    const DeleteSettlementUseCase useCase(repository);

    CHECK_NOTHROW(drogon::sync_wait(useCase.execute(kTripId, "settlement-1", 1)));
    CHECK(repository->stubbedSettlements.empty());
    CHECK(repository->lastRemoveExpectedVersion == 1);
}

DROGON_TEST(DeleteSettlementThrowsNotFoundForUnknownId) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    const DeleteSettlementUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "missing", std::nullopt)), NotFoundError);
}

DROGON_TEST(DeleteSettlementPropagatesVersionConflict) {
    auto repository = std::make_shared<SettlementRepositorySpy>();
    repository->stubbedSettlements = {makeSettlement("settlement-1")};
    const DeleteSettlementUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "settlement-1", 3)), VersionConflictError);
    CHECK(repository->stubbedSettlements.size() == 1);
}
