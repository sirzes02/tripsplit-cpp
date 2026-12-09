#include "features/expenses/domain/usecases/ListExpensesUseCase.h"

#include <memory>
#include <string>
#include <utility>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "shared/errors/NotFoundError.h"
#include "shared/pagination/Page.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::expenses {

ListExpensesUseCase::ListExpensesUseCase(std::shared_ptr<ExpenseRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<shared::Page<Expense>> ListExpensesUseCase::execute(std::string tripId,
                                                                 shared::PageRequest request) const {
    const auto limit = request.resolvedLimit();

    // An unknown trip is a 404, not an empty list: the client most likely has a stale or wrong trip id
    if (!co_await repository_->tripExists(tripId)) {
        throw shared::NotFoundError("trip not found");
    }

    co_return co_await repository_->findPage(std::move(tripId), limit, std::move(request.after));
}

} // namespace tripsplit::expenses
