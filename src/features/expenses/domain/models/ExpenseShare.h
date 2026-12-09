#pragma once

#include <cstdint>
#include <string>

namespace tripsplit::expenses {

// The part of an expense one participant owes.
struct ExpenseShare {
    std::string participantId;
    // 1 to 10000 (10000 = 100 %); the shares of an expense add up to 10000.
    std::int64_t shareBasisPoints = 0;
    // Computed by the server from amountCents and shareBasisPoints (ExpenseSplitter); never read from the client.
    std::int64_t amountOwedCents = 0;
};

} // namespace tripsplit::expenses
