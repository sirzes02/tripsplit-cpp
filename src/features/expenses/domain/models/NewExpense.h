#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "features/expenses/domain/models/ExpenseShare.h"

namespace tripsplit::expenses {

// The data a client provides to create or replace an expense. The trip comes from the URL; the repository assigns
// id and timestamps, and the validator computes the amountOwedCents of each share.
struct NewExpense {
    std::string description;
    std::int64_t amountCents = 0;
    std::string currencyCode;
    std::string paidByParticipantId;
    std::chrono::sys_seconds occurredAt{};
    std::vector<ExpenseShare> shares;
};

} // namespace tripsplit::expenses
