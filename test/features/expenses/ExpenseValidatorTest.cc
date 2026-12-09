#include "features/expenses/domain/validators/ExpenseValidator.h"

#include <functional>
#include <string>
#include <vector>

#include <drogon/drogon_test.h>

#include "features/expenses/domain/models/NewExpense.h"
#include "shared/errors/ValidationError.h"
#include "shared/validation/Money.h"
#include "support/ExpenseTestData.h"

namespace {

using tripsplit::expenses::ExpenseValidator;
using tripsplit::expenses::NewExpense;
using tripsplit::expenses::testdata::kAnaId;
using tripsplit::expenses::testdata::kLuisId;
using tripsplit::expenses::testdata::makeNewExpense;
using tripsplit::expenses::testdata::makeShare;
using tripsplit::shared::ValidationError;

// Each change breaks one rule of an otherwise valid expense
using Change = std::function<void(NewExpense&)>;

NewExpense changed(const Change& change) {
    auto expense = makeNewExpense();
    change(expense);
    return expense;
}

} // namespace

DROGON_TEST(ExpenseValidatorReturnsNormalizedExpense) {
    const auto valid = ExpenseValidator::validate(changed([](NewExpense& expense) {
        expense.description = "  Dinner  ";
        expense.currencyCode = " cop ";
        expense.paidByParticipantId = "  participant-ana ";
        expense.shares[1].participantId = " participant-luis ";
    }));

    CHECK(valid.description == "Dinner");
    CHECK(valid.currencyCode == "COP");
    CHECK(valid.paidByParticipantId == kAnaId);
    CHECK(valid.shares[1].participantId == kLuisId);
}

DROGON_TEST(ExpenseValidatorComputesAmountOwedIgnoringTheGivenOnes) {
    const auto valid = ExpenseValidator::validate(changed([](NewExpense& expense) {
        expense.shares[0].amountOwedCents = 999;
        expense.shares[1].amountOwedCents = 0;
    }));

    REQUIRE(valid.shares.size() == 2);
    CHECK(valid.shares[0].amountOwedCents == 501);
    CHECK(valid.shares[1].amountOwedCents == 500);
}

DROGON_TEST(ExpenseValidatorAcceptsLimits) {
    CHECK_NOTHROW((void)ExpenseValidator::validate(changed([](NewExpense& expense) {
        expense.description = std::string(ExpenseValidator::kMaxDescriptionLength, 'a');
        expense.amountCents = tripsplit::shared::kMaxAmountCents;
    })));
    CHECK_NOTHROW((void)ExpenseValidator::validate(changed([](NewExpense& expense) {
        expense.amountCents = 1;
        expense.shares = {makeShare(kAnaId, 10000)};
    })));
}

DROGON_TEST(ExpenseValidatorRejectsInvalidFields) {
    const std::vector<Change> changes{
        [](NewExpense& expense) { expense.description = "   "; },
        [](NewExpense& expense) { expense.description = std::string(101, 'a'); },
        [](NewExpense& expense) { expense.amountCents = 0; },
        [](NewExpense& expense) { expense.amountCents = -100; },
        [](NewExpense& expense) { expense.amountCents = tripsplit::shared::kMaxAmountCents + 1; },
        [](NewExpense& expense) { expense.currencyCode = "CO"; },
        [](NewExpense& expense) { expense.currencyCode = "COPS"; },
        [](NewExpense& expense) { expense.currencyCode = "C0P"; },
        [](NewExpense& expense) { expense.currencyCode = ""; },
        [](NewExpense& expense) { expense.paidByParticipantId = "  "; },
    };

    for (const auto& change : changes) {
        CHECK_THROWS_AS((void)ExpenseValidator::validate(changed(change)), ValidationError);
    }
}

DROGON_TEST(ExpenseValidatorRejectsInvalidShares) {
    const std::vector<Change> changes{
        [](NewExpense& expense) { expense.shares.clear(); },
        [](NewExpense& expense) { expense.shares = std::vector(101, makeShare("p", 99)); },
        [](NewExpense& expense) { expense.shares[1].participantId = " "; },
        [](NewExpense& expense) { expense.shares = {makeShare(kAnaId, 0), makeShare(kLuisId, 10000)}; },
        [](NewExpense& expense) { expense.shares = {makeShare(kAnaId, 10001)}; },
        [](NewExpense& expense) { expense.shares = {makeShare(kAnaId, 5000), makeShare(kAnaId, 5000)}; },
        [](NewExpense& expense) { expense.shares = {makeShare(kAnaId, 5000), makeShare(kLuisId, 4999)}; },
        [](NewExpense& expense) { expense.shares = {makeShare(kAnaId, 6000), makeShare(kLuisId, 6000)}; },
    };

    for (const auto& change : changes) {
        CHECK_THROWS_AS((void)ExpenseValidator::validate(changed(change)), ValidationError);
    }
}
