#pragma once

#include <memory>
#include <string>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/repositories/ExpenseRepository.h"
#include "shared/pagination/Page.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::expenses {

class ListExpensesUseCase {
public:
    explicit ListExpensesUseCase(std::shared_ptr<ExpenseRepository> repository);

    // Throws shared::ValidationError when the requested limit is out of range (see PageRequest) and
    // shared::NotFoundError("trip not found") when the trip does not exist.
    [[nodiscard]] drogon::Task<shared::Page<Expense>> execute(std::string tripId, shared::PageRequest request) const;

private:
    std::shared_ptr<ExpenseRepository> repository_;
};

} // namespace tripsplit::expenses
