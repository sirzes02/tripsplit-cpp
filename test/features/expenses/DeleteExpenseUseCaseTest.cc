#include "features/expenses/domain/usecases/DeleteExpenseUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ExpenseRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/ExpenseTestData.h"

namespace {

using tripsplit::expenses::DeleteExpenseUseCase;
using tripsplit::expenses::ExpenseRepositorySpy;
using tripsplit::expenses::testdata::kTripId;
using tripsplit::expenses::testdata::makeExpense;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::VersionConflictError;

} // namespace

DROGON_TEST(DeleteExpenseRemovesStoredExpense) {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    repository->stubbedExpenses = {makeExpense("expense-1")};
    const DeleteExpenseUseCase useCase(repository);

    CHECK_NOTHROW(drogon::sync_wait(useCase.execute(kTripId, "expense-1", 1)));
    CHECK(repository->stubbedExpenses.empty());
    CHECK(repository->lastRemoveExpectedVersion == 1);
}

DROGON_TEST(DeleteExpenseThrowsNotFoundForUnknownId) {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    const DeleteExpenseUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "missing", std::nullopt)), NotFoundError);
}

DROGON_TEST(DeleteExpensePropagatesVersionConflict) {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    repository->stubbedExpenses = {makeExpense("expense-1")};
    const DeleteExpenseUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "expense-1", 3)), VersionConflictError);
    CHECK(repository->stubbedExpenses.size() == 1);
}
