#include "features/expenses/domain/usecases/ListExpensesUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ExpenseRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "support/ExpenseTestData.h"

namespace {

using tripsplit::expenses::ExpenseRepositorySpy;
using tripsplit::expenses::ListExpensesUseCase;
using tripsplit::expenses::testdata::kTripId;
using tripsplit::expenses::testdata::makeExpense;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::PageRequest;

} // namespace

DROGON_TEST(ListExpensesReturnsPageOfTheTrip) {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    repository->stubbedPage.items = {makeExpense("expense-1"), makeExpense("expense-2")};
    const ListExpensesUseCase useCase(repository);

    const auto page = drogon::sync_wait(useCase.execute(kTripId, PageRequest{}));

    CHECK(page.items.size() == 2);
    CHECK(repository->findPageCallCount == 1);
    CHECK(repository->lastPageTripId == kTripId);
    CHECK(repository->lastPageLimit.has_value());
}

DROGON_TEST(ListExpensesThrowsNotFoundForUnknownTrip) {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    const ListExpensesUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute("missing-trip", PageRequest{})), NotFoundError);
    CHECK(repository->findPageCallCount == 0);
}
