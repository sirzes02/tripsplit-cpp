#pragma once

#include <memory>

#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "features/expenses/domain/usecases/CreateExpenseUseCase.h"
#include "features/expenses/domain/usecases/DeleteExpenseUseCase.h"
#include "features/expenses/domain/usecases/GetExpenseUseCase.h"
#include "features/expenses/domain/usecases/ListExpensesUseCase.h"
#include "features/expenses/domain/usecases/UpdateExpenseUseCase.h"

namespace tripsplit::expenses {

// The use cases of the expenses feature, all built on one repository. AppDependencies builds it once and
// ExpensesController receives it whole, so a new use case does not grow every constructor in between.
struct ExpenseUseCases {
    explicit ExpenseUseCases(const std::shared_ptr<ExpenseRepository>& repository)
        : create(repository), list(repository), get(repository), update(repository), remove(repository) {}

    CreateExpenseUseCase create;
    ListExpensesUseCase list;
    GetExpenseUseCase get;
    UpdateExpenseUseCase update;
    DeleteExpenseUseCase remove;
};

} // namespace tripsplit::expenses
