#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <drogon/utils/coroutine.h>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::expenses {

// Every expense belongs to a trip: each method takes the tripId of the URL, and an expense of another trip is treated
// as one that does not exist. Expenses always come with their shares.
class ExpenseRepository {
public:
    virtual ~ExpenseRepository() = default;

    // Throws shared::NotFoundError if the trip does not exist and shared::ValidationError if the payer or a participant
    // of the shares is not a participant of the trip.
    virtual drogon::Task<Expense> create(std::string tripId, NewExpense newExpense) = 0;
    virtual drogon::Task<bool> tripExists(std::string tripId) = 0;
    // Up to `limit` expenses of the trip ordered by createdAt then id, both descending, starting right after `after`
    // (or at the newest one). nextCursor is set only when more expenses follow.
    virtual drogon::Task<shared::Page<Expense>> findPage(std::string tripId, std::size_t limit,
                                                         std::optional<shared::Cursor> after) = 0;
    virtual drogon::Task<std::optional<Expense>> findById(std::string tripId, std::string expenseId) = 0;
    // Replaces the expense and its shares only if it is still at `expectedVersion` (any version when nullopt): bumps
    // version, sets updatedAt. Returns nullopt if the expense does not exist in the trip; throws
    // shared::VersionConflictError if its version is different and shared::ValidationError as create does.
    virtual drogon::Task<std::optional<Expense>> update(std::string tripId, std::string expenseId, NewExpense changes,
                                                        std::optional<std::int64_t> expectedVersion) = 0;
    // Deletes the expense and its shares. Returns false if the expense does not exist in the trip; throws
    // shared::VersionConflictError as update does.
    virtual drogon::Task<bool> remove(std::string tripId, std::string expenseId,
                                      std::optional<std::int64_t> expectedVersion) = 0;
};

} // namespace tripsplit::expenses
