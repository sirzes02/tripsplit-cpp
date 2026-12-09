#include "features/expenses/domain/services/ExpenseSplitter.h"

#include <cstdint>
#include <numeric>
#include <vector>

#include <drogon/drogon_test.h>

#include "features/expenses/domain/models/ExpenseShare.h"
#include "features/expenses/domain/validators/ExpenseValidator.h"
#include "support/ExpenseTestData.h"

namespace {

using tripsplit::expenses::ExpenseShare;
using tripsplit::expenses::ExpenseSplitter;
using tripsplit::expenses::ExpenseValidator;
using tripsplit::expenses::testdata::makeShare;

std::vector<ExpenseShare> inThirds() {
    return {makeShare("a", 3333), makeShare("b", 3333), makeShare("c", 3334)};
}

std::int64_t totalOwed(const std::vector<ExpenseShare>& shares) {
    return std::accumulate(shares.begin(), shares.end(), std::int64_t{0},
                           [](std::int64_t total, const ExpenseShare& share) { return total + share.amountOwedCents; });
}

} // namespace

DROGON_TEST(ExpenseSplitterSplitsEvenAmountExactly) {
    const auto shares = ExpenseSplitter::split(1000, {makeShare("a", 5000), makeShare("b", 5000)});

    REQUIRE(shares.size() == 2);
    CHECK(shares[0].amountOwedCents == 500);
    CHECK(shares[1].amountOwedCents == 500);
}

DROGON_TEST(ExpenseSplitterGivesLeftoverCentToEarlierShareOnTie) {
    const auto shares = ExpenseSplitter::split(1001, {makeShare("a", 5000), makeShare("b", 5000)});

    REQUIRE(shares.size() == 2);
    CHECK(shares[0].amountOwedCents == 501);
    CHECK(shares[1].amountOwedCents == 500);
}

DROGON_TEST(ExpenseSplitterGivesLeftoverCentsToLargestRemainders) {
    const auto shares = ExpenseSplitter::split(100, inThirds());

    REQUIRE(shares.size() == 3);
    CHECK(shares[0].amountOwedCents == 33);
    CHECK(shares[1].amountOwedCents == 33);
    CHECK(shares[2].amountOwedCents == 34);
}

DROGON_TEST(ExpenseSplitterSplitsOneCent) {
    const auto shares = ExpenseSplitter::split(1, inThirds());

    REQUIRE(shares.size() == 3);
    CHECK(shares[0].amountOwedCents == 0);
    CHECK(shares[1].amountOwedCents == 0);
    CHECK(shares[2].amountOwedCents == 1);
}

DROGON_TEST(ExpenseSplitterKeepsOrderAndBasisPointsOfShares) {
    const auto shares = ExpenseSplitter::split(100, inThirds());

    REQUIRE(shares.size() == 3);
    CHECK(shares[0].participantId == "a");
    CHECK(shares[1].participantId == "b");
    CHECK(shares[2].participantId == "c");
    CHECK(shares[2].shareBasisPoints == 3334);
}

DROGON_TEST(ExpenseSplitterTotalAlwaysMatchesAmount) {
    // Sevenths: 6 x 1428 + 1432 = 10000
    std::vector<ExpenseShare> sevenths(6, makeShare("p", 1428));
    sevenths.push_back(makeShare("last", 1432));

    for (const std::int64_t amountCents :
         {std::int64_t{1}, std::int64_t{7}, std::int64_t{999}, std::int64_t{1'000'001}, std::int64_t{123'456'789}}) {
        CHECK(totalOwed(ExpenseSplitter::split(amountCents, sevenths)) == amountCents);
    }
}

DROGON_TEST(ExpenseSplitterHandlesLargestAmountWithoutOverflow) {
    const auto shares = ExpenseSplitter::split(ExpenseValidator::kMaxAmountCents, inThirds());

    CHECK(totalOwed(shares) == ExpenseValidator::kMaxAmountCents);
    CHECK(shares[2].amountOwedCents == 333'400'000'000);
}
