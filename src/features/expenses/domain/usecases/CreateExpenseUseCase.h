#pragma once

#include <memory>
#include <string>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"

namespace tripsplit::expenses {

class CreateExpenseUseCase {
public:
    explicit CreateExpenseUseCase(std::shared_ptr<ExpenseRepository> repository);

    // Throws shared::NotFoundError("trip not found") when the trip does not exist.
    [[nodiscard]] drogon::Task<Expense> execute(std::string tripId, NewExpense newExpense) const;

private:
    std::shared_ptr<ExpenseRepository> repository_;
};

} // namespace tripsplit::expenses
