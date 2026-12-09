#pragma once

#include <vector>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/ExpenseShare.h"
#include <Expenses.h>

namespace tripsplit::expenses {

struct ExpenseMapper {
    // The shares come from expense_shares, which the expenses row does not hold
    [[nodiscard]] static Expense toDomain(const drogon_model::sqlite3::Expenses& model,
                                          std::vector<ExpenseShare> shares);

    // Only the expenses row: the repository writes the shares to expense_shares itself.
    [[nodiscard]] static drogon_model::sqlite3::Expenses toModel(const Expense& expense);

    // One row of expense_shares, which has no generated model (models/model.json): it is only used through its expense.
    [[nodiscard]] static ExpenseShare shareFromRow(const drogon::orm::Row& row);
};

} // namespace tripsplit::expenses
