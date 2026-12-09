#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <drogon/orm/DbClient.h>

#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "shared/ids/IdGenerator.h"
#include "shared/time/Clock.h"

namespace tripsplit::expenses {

class SqliteExpenseRepository final : public ExpenseRepository {
public:
    // The clock sets createdAt and updatedAt, the generator the ids; the DB client is looked up by name on each call.
    SqliteExpenseRepository(std::shared_ptr<const shared::Clock> clock,
                            std::shared_ptr<shared::IdGenerator> idGenerator, std::string dbClientName = "default");

    drogon::Task<Expense> create(std::string tripId, NewExpense newExpense) override;
    drogon::Task<bool> tripExists(std::string tripId) override;
    drogon::Task<shared::Page<Expense>> findPage(std::string tripId, std::size_t limit,
                                                 std::optional<shared::Cursor> after) override;
    drogon::Task<std::optional<Expense>> findById(std::string tripId, std::string expenseId) override;
    drogon::Task<std::optional<Expense>> update(std::string tripId, std::string expenseId, NewExpense changes,
                                                std::optional<std::int64_t> expectedVersion) override;
    drogon::Task<bool> remove(std::string tripId, std::string expenseId,
                              std::optional<std::int64_t> expectedVersion) override;

private:
    [[nodiscard]] drogon::orm::DbClientPtr dbClient() const;

    std::shared_ptr<const shared::Clock> clock_;
    std::shared_ptr<shared::IdGenerator> idGenerator_;
    std::string dbClientName_;
};

} // namespace tripsplit::expenses
