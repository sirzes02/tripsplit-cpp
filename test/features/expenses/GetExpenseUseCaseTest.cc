#include "features/expenses/domain/usecases/GetExpenseUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ExpenseRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "support/ExpenseTestData.h"

namespace {

using tripsplit::expenses::ExpenseRepositorySpy;
using tripsplit::expenses::GetExpenseUseCase;
using tripsplit::expenses::testdata::kTripId;
using tripsplit::expenses::testdata::makeExpense;
using tripsplit::shared::NotFoundError;

} // namespace

DROGON_TEST(GetExpenseReturnsStoredExpense) {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    repository->stubbedExpenses = {makeExpense("expense-1")};
    const GetExpenseUseCase useCase(repository);

    const auto expense = drogon::sync_wait(useCase.execute(kTripId, "expense-1"));

    CHECK(expense.id == "expense-1");
    CHECK(expense.shares.size() == 2);
    CHECK(repository->lastFoundExpenseId == "expense-1");
}

DROGON_TEST(GetExpenseThrowsNotFoundForUnknownId) {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    const GetExpenseUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "missing")), NotFoundError);
}

DROGON_TEST(GetExpenseThrowsNotFoundForExpenseOfAnotherTrip) {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    repository->stubbedExpenses = {makeExpense("expense-1", "trip-2")};
    const GetExpenseUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "expense-1")), NotFoundError);
}
