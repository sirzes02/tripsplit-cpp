#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/expenses/domain/repositories/ExpenseRepository.h"

namespace tripsplit::expenses {

class DeleteExpenseUseCase {
public:
    explicit DeleteExpenseUseCase(std::shared_ptr<ExpenseRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to delete whatever is stored.
    [[nodiscard]] drogon::Task<> execute(std::string tripId, std::string expenseId,
                                         std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<ExpenseRepository> repository_;
};

} // namespace tripsplit::expenses
