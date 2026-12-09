#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "features/expenses/domain/models/ExpenseShare.h"

namespace tripsplit::expenses {

// Something a participant paid during a trip, and how it is split among the participants.
struct Expense {
    std::string id;
    std::string tripId;
    std::string description;
    // Money is always an integer number of cents (minor units), never a floating point number.
    std::int64_t amountCents = 0;
    // ISO 4217, three uppercase letters: "COP", "USD".
    std::string currencyCode;
    std::string paidByParticipantId;
    // When it was paid, as the client says; createdAt is when the server stored it.
    std::chrono::sys_seconds occurredAt{};
    // In the order the client sent them; their amountOwedCents add up to amountCents.
    std::vector<ExpenseShare> shares;
    std::chrono::sys_seconds createdAt{};
    std::chrono::sys_seconds updatedAt{};
    // Starts at 1 and goes up by one on every update; clients send it back (If-Match) to avoid overwriting changes.
    std::int64_t version = 1;
};

} // namespace tripsplit::expenses
