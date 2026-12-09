#include "features/expenses/domain/usecases/UpdateExpenseUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "features/expenses/domain/validators/ExpenseValidator.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::expenses {

UpdateExpenseUseCase::UpdateExpenseUseCase(std::shared_ptr<ExpenseRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<Expense> UpdateExpenseUseCase::execute(std::string tripId, std::string expenseId, NewExpense changes,
                                                    std::optional<std::int64_t> expectedVersion) const {
    NewExpense validChanges = ExpenseValidator::validate(std::move(changes));
    auto expense =
        co_await repository_->update(std::move(tripId), std::move(expenseId), std::move(validChanges), expectedVersion);

    if (!expense) {
        throw shared::NotFoundError("expense not found");
    }

    co_return std::move(*expense);
}

} // namespace tripsplit::expenses
