#include "features/expenses/domain/services/ExpenseSplitter.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <numeric>
#include <vector>

#include "features/expenses/domain/models/ExpenseShare.h"

namespace tripsplit::expenses {

std::vector<ExpenseShare> ExpenseSplitter::split(std::int64_t amountCents, std::vector<ExpenseShare> shares) {
    std::vector<std::int64_t> remainders;
    remainders.reserve(shares.size());
    std::int64_t assigned = 0;

    for (auto& share : shares) {
        // At most 10^12 * 10^4 (ExpenseValidator limits): fits in int64_t
        const std::int64_t exact = amountCents * share.shareBasisPoints;
        share.amountOwedCents = exact / kWholeBasisPoints;
        remainders.push_back(exact % kWholeBasisPoints);
        assigned += share.amountOwedCents;
    }

    // Indexes of the shares, largest remainder first; stable, so on a tie the earlier share comes first
    std::vector<std::size_t> order(shares.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::ranges::stable_sort(order, std::greater{}, [&remainders](std::size_t index) { return remainders[index]; });

    // Each remainder is less than one cent, so fewer cents are left over than there are shares
    const auto leftover = static_cast<std::size_t>(amountCents - assigned);

    for (std::size_t position = 0; position < leftover; ++position) {
        ++shares[order[position]].amountOwedCents;
    }

    return shares;
}

} // namespace tripsplit::expenses
