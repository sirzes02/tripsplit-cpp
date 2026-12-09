#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "mocks/RepositorySpyBase.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::expenses {

class ExpenseRepositorySpy final : public ExpenseRepository,
                                   public testsupport::RepositorySpyBase<Expense, NewExpense> {
public:
    ExpenseRepositorySpy() : RepositorySpyBase("expense-1") {}

    // ExpenseRepository
    drogon::Task<Expense> create(std::string tripId, NewExpense newExpense) override {
        co_return recordCreate(std::move(tripId), std::move(newExpense));
    }

    drogon::Task<bool> tripExists(std::string tripId) override { co_return recordTripExists(tripId); }

    drogon::Task<shared::Page<Expense>> findPage(std::string tripId, std::size_t limit,
                                                 std::optional<shared::Cursor> after) override {
        co_return recordFindPage(std::move(tripId), limit, std::move(after));
    }

    drogon::Task<std::optional<Expense>> findById(std::string tripId, std::string expenseId) override {
        co_return recordFindById(tripId, expenseId);
    }

    drogon::Task<std::optional<Expense>> update(std::string tripId, std::string expenseId, NewExpense changes,
                                                std::optional<std::int64_t> expectedVersion) override {
        co_return recordUpdate(tripId, expenseId, std::move(changes), expectedVersion);
    }

    drogon::Task<bool> remove(std::string tripId, std::string expenseId,
                              std::optional<std::int64_t> expectedVersion) override {
        co_return recordRemove(tripId, expenseId, expectedVersion);
    }

protected:
    Expense makeEntity(const TripId& tripId, NewExpense newExpense) const override {
        return Expense{
            .id = stubbedId,
            .tripId = tripId.value_or(""),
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

    void applyChanges(Expense& expense, NewExpense changes) const override {
        expense.description = std::move(changes.description);
        expense.amountCents = changes.amountCents;
        expense.currencyCode = std::move(changes.currencyCode);
        expense.paidByParticipantId = std::move(changes.paidByParticipantId);
        expense.occurredAt = changes.occurredAt;
        expense.shares = std::move(changes.shares);
    }
};

} // namespace tripsplit::expenses
