#include "features/expenses/domain/usecases/CreateExpenseUseCase.h"

#include <memory>
#include <stdexcept>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ExpenseRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "support/ExpenseTestData.h"

namespace {

using tripsplit::expenses::CreateExpenseUseCase;
using tripsplit::expenses::ExpenseRepositorySpy;
using tripsplit::expenses::testdata::kAnaId;
using tripsplit::expenses::testdata::kLuisId;
using tripsplit::expenses::testdata::kTripId;
using tripsplit::expenses::testdata::makeNewExpense;
using tripsplit::expenses::testdata::makeShare;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;

// SUT Factory

struct Sut {
    std::shared_ptr<ExpenseRepositorySpy> repository;
    CreateExpenseUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<ExpenseRepositorySpy>();

    return Sut{repository, CreateExpenseUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(CreateExpenseReturnsExpenseFromRepository) {
    auto sut = makeSut();
    const auto expense = drogon::sync_wait(sut.useCase.execute(kTripId, makeNewExpense()));

    CHECK(expense.id == "expense-1");
    CHECK(expense.tripId == kTripId);
    CHECK(expense.amountCents == 1001);
    CHECK(expense.shares.size() == 2);
    CHECK(sut.repository->createCallCount == 1);
    CHECK(sut.repository->lastCreateTripId == kTripId);
}

DROGON_TEST(CreateExpenseStoresNormalizedExpense) {
    auto sut = makeSut();
    auto newExpense = makeNewExpense();
    newExpense.description = "  Dinner ";
    newExpense.currencyCode = "cop";

    (void)drogon::sync_wait(sut.useCase.execute(kTripId, newExpense));

    REQUIRE(sut.repository->lastCreatedExpense.has_value());
    CHECK(sut.repository->lastCreatedExpense->description == "Dinner");
    CHECK(sut.repository->lastCreatedExpense->currencyCode == "COP");
}

DROGON_TEST(CreateExpenseComputesAmountOwedOfEachShare) {
    auto sut = makeSut();
    auto newExpense = makeNewExpense();
    newExpense.amountCents = 100;
    newExpense.shares = {makeShare(kAnaId, 3333, 999), makeShare(kLuisId, 3333), makeShare("participant-3", 3334)};

    (void)drogon::sync_wait(sut.useCase.execute(kTripId, newExpense));

    REQUIRE(sut.repository->lastCreatedExpense.has_value());
    const auto& shares = sut.repository->lastCreatedExpense->shares;
    REQUIRE(shares.size() == 3);
    CHECK(shares[0].amountOwedCents == 33);
    CHECK(shares[1].amountOwedCents == 33);
    CHECK(shares[2].amountOwedCents == 34);
}

DROGON_TEST(CreateExpenseRejectsInvalidExpenseWithoutCallingRepository) {
    auto sut = makeSut();
    auto newExpense = makeNewExpense();
    newExpense.shares = {makeShare(kAnaId, 5000), makeShare(kLuisId, 4000)};

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, newExpense)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateExpensePropagatesUnknownTrip) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing-trip", makeNewExpense())), NotFoundError);
}

DROGON_TEST(CreateExpensePropagatesRepositoryErrors) {
    auto sut = makeSut();
    sut.repository->errorToThrow = std::runtime_error("database is down");

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, makeNewExpense())), std::runtime_error);
}
