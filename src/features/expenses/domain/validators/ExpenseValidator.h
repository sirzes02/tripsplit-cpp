#pragma once

#include <cstddef>
#include <cstdint>

#include "features/expenses/domain/models/NewExpense.h"

namespace tripsplit::expenses {

struct ExpenseValidator {
    static constexpr std::size_t kMaxDescriptionLength = 100;          // characters, not bytes
    static constexpr std::int64_t kMaxAmountCents = 1'000'000'000'000; // 10^10 in major units: room for COP
    static constexpr std::size_t kMaxShares = 100;

    // Returns the expense ready to store: text trimmed, currencyCode in uppercase and the amountOwedCents of each share
    // computed (ExpenseSplitter). Throws shared::ValidationError when the expense breaks a business rule.
    // Whether the participants belong to the trip is checked by the repository, which has the data.
    [[nodiscard]] static NewExpense validate(NewExpense expense);
};

} // namespace tripsplit::expenses
