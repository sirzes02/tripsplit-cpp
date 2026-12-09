#pragma once

#include <cstdint>
#include <vector>

#include "features/expenses/domain/models/ExpenseShare.h"

namespace tripsplit::expenses {

struct ExpenseSplitter {
    static constexpr std::int64_t kWholeBasisPoints = 10000; // 100%

    // Returns the shares with amountOwedCents filled so that they add up to amountCents exactly. Each share gets
    // amountCents * shareBasisPoints / 10000 rounded down; the cents left over go one each to the shares that lost the
    // most in the rounding (the earlier one on a tie). The basis points must add up to kWholeBasisPoints.
    [[nodiscard]] static std::vector<ExpenseShare> split(std::int64_t amountCents, std::vector<ExpenseShare> shares);
};

} // namespace tripsplit::expenses
