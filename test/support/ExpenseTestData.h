#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <utility>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/ExpenseShare.h"
#include "features/expenses/domain/models/NewExpense.h"

namespace tripsplit::expenses::testdata {

inline constexpr auto kTripId = "trip-1";
inline constexpr auto kAnaId = "participant-ana";
inline constexpr auto kLuisId = "participant-luis";

// 2027-01-11T20:00:00Z
inline constexpr std::chrono::sys_seconds kOccurredAt =
    std::chrono::sys_days{std::chrono::year{2027} / 1 / 11} + std::chrono::hours{20};

inline ExpenseShare makeShare(std::string participantId, std::int64_t shareBasisPoints,
                              std::int64_t amountOwedCents = 0) {
    return ExpenseShare{.participantId = std::move(participantId),
                        .shareBasisPoints = shareBasisPoints,
                        .amountOwedCents = amountOwedCents};
}

// 10.01 COP paid by Ana and split in halves, as ExpenseValidator leaves it: Ana owes the odd cent.
inline NewExpense makeNewExpense() {
    return NewExpense{.description = "Dinner",
                      .amountCents = 1001,
                      .currencyCode = "COP",
                      .paidByParticipantId = kAnaId,
                      .occurredAt = kOccurredAt,
                      .shares = {makeShare(kAnaId, 5000, 501), makeShare(kLuisId, 5000, 500)}};
}

inline Expense makeExpense(std::string id, std::string tripId = kTripId) {
    NewExpense data = makeNewExpense();

    return Expense{
        .id = std::move(id),
        .tripId = std::move(tripId),
        .description = std::move(data.description),
        .amountCents = data.amountCents,
        .currencyCode = std::move(data.currencyCode),
        .paidByParticipantId = std::move(data.paidByParticipantId),
        .occurredAt = data.occurredAt,
        .shares = std::move(data.shares),
        .createdAt = {},
        .updatedAt = {},
        .version = 1,
    };
}

} // namespace tripsplit::expenses::testdata
