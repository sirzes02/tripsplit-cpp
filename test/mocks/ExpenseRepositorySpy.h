#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::expenses {

class ExpenseRepositorySpy final : public ExpenseRepository {
public:
    // Stubbed Data
    std::string stubbedId = "expense-1";
    std::chrono::sys_seconds stubbedCreatedAt{};
    std::set<std::string> stubbedTripIds{"trip-1"};
    std::vector<Expense> stubbedExpenses;
    shared::Page<Expense> stubbedPage;

    // Error Injection
    std::optional<std::runtime_error> errorToThrow;

    // Call Counts
    int createCallCount = 0;
    std::optional<std::string> lastCreateTripId;
    std::optional<NewExpense> lastCreatedExpense;
    int tripExistsCallCount = 0;
    int findPageCallCount = 0;
    std::optional<std::string> lastPageTripId;
    std::optional<std::size_t> lastPageLimit;
    std::optional<shared::Cursor> lastPageAfter;
    int findByIdCallCount = 0;
    std::optional<std::string> lastFoundExpenseId;
    int updateCallCount = 0;
    std::optional<std::string> lastUpdatedExpenseId;
    std::optional<NewExpense> lastUpdateChanges;
    std::optional<std::int64_t> lastUpdateExpectedVersion;
    int removeCallCount = 0;
    std::optional<std::string> lastRemovedExpenseId;
    std::optional<std::int64_t> lastRemoveExpectedVersion;

    // ExpenseRepository
    drogon::Task<Expense> create(std::string tripId, NewExpense newExpense) override {
        ++createCallCount;
        lastCreateTripId = tripId;
        lastCreatedExpense = newExpense;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        if (!stubbedTripIds.contains(tripId)) {
            throw shared::NotFoundError("trip not found");
        }

        co_return Expense{
            .id = stubbedId,
            .tripId = std::move(tripId),
            .description = std::move(newExpense.description),
            .amountCents = newExpense.amountCents,
            .currencyCode = std::move(newExpense.currencyCode),
            .paidByParticipantId = std::move(newExpense.paidByParticipantId),
            .occurredAt = newExpense.occurredAt,
            .shares = std::move(newExpense.shares),
            .createdAt = stubbedCreatedAt,
            .updatedAt = stubbedCreatedAt,
            .version = 1,
        };
    }

    drogon::Task<bool> tripExists(std::string tripId) override {
        ++tripExistsCallCount;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedTripIds.contains(tripId);
    }

    drogon::Task<shared::Page<Expense>> findPage(std::string tripId, std::size_t limit,
                                                 std::optional<shared::Cursor> after) override {
        ++findPageCallCount;
        lastPageTripId = std::move(tripId);
        lastPageLimit = limit;
        lastPageAfter = std::move(after);

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedPage;
    }

    drogon::Task<std::optional<Expense>> findById(std::string tripId, std::string expenseId) override {
        ++findByIdCallCount;
        lastFoundExpenseId = expenseId;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, expenseId);

        if (match == stubbedExpenses.end()) {
            co_return std::nullopt;
        }

        co_return *match;
    }

    drogon::Task<std::optional<Expense>> update(std::string tripId, std::string expenseId, NewExpense changes,
                                                std::optional<std::int64_t> expectedVersion) override {
        ++updateCallCount;
        lastUpdatedExpenseId = expenseId;
        lastUpdateChanges = changes;
        lastUpdateExpectedVersion = expectedVersion;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, expenseId);

        if (match == stubbedExpenses.end()) {
            co_return std::nullopt;
        }

        throwIfVersionDiffers(*match, expectedVersion);

        match->description = std::move(changes.description);
        match->amountCents = changes.amountCents;
        match->currencyCode = std::move(changes.currencyCode);
        match->paidByParticipantId = std::move(changes.paidByParticipantId);
        match->occurredAt = changes.occurredAt;
        match->shares = std::move(changes.shares);
        ++match->version;

        co_return *match;
    }

    drogon::Task<bool> remove(std::string tripId, std::string expenseId,
                              std::optional<std::int64_t> expectedVersion) override {
        ++removeCallCount;
        lastRemovedExpenseId = expenseId;
        lastRemoveExpectedVersion = expectedVersion;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, expenseId);

        if (match == stubbedExpenses.end()) {
            co_return false;
        }

        throwIfVersionDiffers(*match, expectedVersion);
        stubbedExpenses.erase(match);

        co_return true;
    }

private:
    std::vector<Expense>::iterator find(const std::string& tripId, const std::string& expenseId) {
        return std::ranges::find_if(stubbedExpenses, [&](const Expense& expense) {
            return expense.tripId == tripId && expense.id == expenseId;
        });
    }

    // Same contract as the real repository: a stale expectedVersion is an error
    static void throwIfVersionDiffers(const Expense& expense, std::optional<std::int64_t> expectedVersion) {
        if (expectedVersion && expense.version != *expectedVersion) {
            throw shared::VersionConflictError("version conflict");
        }
    }
};

} // namespace tripsplit::expenses
