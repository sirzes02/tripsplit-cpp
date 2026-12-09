#include "features/expenses/domain/usecases/DeleteExpenseUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::expenses {

DeleteExpenseUseCase::DeleteExpenseUseCase(std::shared_ptr<ExpenseRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<> DeleteExpenseUseCase::execute(std::string tripId, std::string expenseId,
                                             std::optional<std::int64_t> expectedVersion) const {
    const bool removed = co_await repository_->remove(std::move(tripId), std::move(expenseId), expectedVersion);

    if (!removed) {
        throw shared::NotFoundError("expense not found");
    }
}

} // namespace tripsplit::expenses
