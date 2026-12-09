#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"

namespace tripsplit::expenses {

class UpdateExpenseUseCase {
public:
    explicit UpdateExpenseUseCase(std::shared_ptr<ExpenseRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to overwrite whatever is stored.
    [[nodiscard]] drogon::Task<Expense> execute(std::string tripId, std::string expenseId, NewExpense changes,
                                                std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<ExpenseRepository> repository_;
};

} // namespace tripsplit::expenses
