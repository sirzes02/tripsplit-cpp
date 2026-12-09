#include "features/expenses/domain/usecases/GetExpenseUseCase.h"

#include <memory>
#include <string>
#include <utility>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::expenses {

GetExpenseUseCase::GetExpenseUseCase(std::shared_ptr<ExpenseRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<Expense> GetExpenseUseCase::execute(std::string tripId, std::string expenseId) const {
    auto expense = co_await repository_->findById(std::move(tripId), std::move(expenseId));

    if (!expense) {
        throw shared::NotFoundError("expense not found");
    }

    co_return std::move(*expense);
}

} // namespace tripsplit::expenses
