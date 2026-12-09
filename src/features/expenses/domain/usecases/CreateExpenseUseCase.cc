#include "features/expenses/domain/usecases/CreateExpenseUseCase.h"

#include <memory>
#include <string>
#include <utility>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "features/expenses/domain/validators/ExpenseValidator.h"

namespace tripsplit::expenses {

CreateExpenseUseCase::CreateExpenseUseCase(std::shared_ptr<ExpenseRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<Expense> CreateExpenseUseCase::execute(std::string tripId, NewExpense newExpense) const {
    NewExpense expense = ExpenseValidator::validate(std::move(newExpense));

    co_return co_await repository_->create(std::move(tripId), std::move(expense));
}

} // namespace tripsplit::expenses
