#include "features/expenses/domain/usecases/UpdateExpenseUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ExpenseRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/ExpenseTestData.h"

namespace {

using tripsplit::expenses::ExpenseRepositorySpy;
using tripsplit::expenses::NewExpense;
using tripsplit::expenses::UpdateExpenseUseCase;
using tripsplit::expenses::testdata::kLuisId;
using tripsplit::expenses::testdata::kTripId;
using tripsplit::expenses::testdata::makeExpense;
using tripsplit::expenses::testdata::makeNewExpense;
using tripsplit::expenses::testdata::makeShare;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;
using tripsplit::shared::VersionConflictError;

// SUT Factory

struct Sut {
    std::shared_ptr<ExpenseRepositorySpy> repository;
    UpdateExpenseUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<ExpenseRepositorySpy>();
    repository->stubbedItems = {makeExpense("expense-1")};

    return Sut{.repository = repository, .useCase = UpdateExpenseUseCase(repository)};
}

// Luis paid 30.00 USD alone
NewExpense makeChanges() {
    auto changes = makeNewExpense();
    changes.description = "Taxi";
    changes.amountCents = 3000;
    changes.currencyCode = "usd";
    changes.paidByParticipantId = kLuisId;
    changes.shares = {makeShare(kLuisId, 10000)};
    return changes;
}

} // namespace

// execute

DROGON_TEST(UpdateExpenseReturnsUpdatedExpense) {
    auto sut = makeSut();

    const auto expense = drogon::sync_wait(sut.useCase.execute(kTripId, "expense-1", makeChanges(), 1));

    CHECK(expense.id == "expense-1");
    CHECK(expense.description == "Taxi");
    CHECK(expense.currencyCode == "USD");
    CHECK(expense.paidByParticipantId == kLuisId);
    REQUIRE(expense.shares.size() == 1);
    CHECK(expense.shares[0].amountOwedCents == 3000);
    CHECK(expense.version == 2);
    CHECK(sut.repository->lastUpdateExpectedVersion == 1);
}

DROGON_TEST(UpdateExpenseThrowsNotFoundForUnknownId) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "missing", makeChanges(), std::nullopt)),
                    NotFoundError);
}

DROGON_TEST(UpdateExpenseRejectsInvalidChangesWithoutCallingRepository) {
    auto sut = makeSut();
    auto changes = makeChanges();
    changes.amountCents = 0;

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "expense-1", changes, std::nullopt)),
                    ValidationError);
    CHECK(sut.repository->updateCallCount == 0);
}

DROGON_TEST(UpdateExpensePropagatesVersionConflict) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "expense-1", makeChanges(), 7)),
                    VersionConflictError);
}
