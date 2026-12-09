#pragma once

#include <memory>
#include <string>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"

namespace tripsplit::expenses {

class GetExpenseUseCase {
public:
    explicit GetExpenseUseCase(std::shared_ptr<ExpenseRepository> repository);

    [[nodiscard]] drogon::Task<Expense> execute(std::string tripId, std::string expenseId) const;

private:
    std::shared_ptr<ExpenseRepository> repository_;
};

} // namespace tripsplit::expenses
