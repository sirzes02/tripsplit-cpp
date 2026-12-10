#pragma once

#include <json/value.h>

#include "api/openapi/Schema.h"
#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/NewExpense.h"

namespace tripsplit::expenses {

// Request and response bodies of the expenses API. Lists use api::PageJson with toJson(Expense) for each item.
struct ExpenseDto {
    // Each share is { participantId, shareBasisPoints }; an amountOwedCents sent by the client is ignored (the server
    // computes it).
    [[nodiscard]] static NewExpense fromJson(const Json::Value& json);
    [[nodiscard]] static Json::Value toJson(const Expense& expense);

    // OpenAPI schemas of the bodies (docs/openapi.json, api::openapi::DocumentedInputDto): Expense is what toJson
    // writes, ExpenseInput what fromJson reads. ExpenseDtoTest checks them against both.
    static constexpr auto kSchemaName = "Expense";
    [[nodiscard]] static api::openapi::Schema schema();
    [[nodiscard]] static api::openapi::Schema inputSchema();
};

} // namespace tripsplit::expenses
