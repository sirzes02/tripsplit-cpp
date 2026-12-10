#include "features/expenses/api/controllers/ExpensesController.h"

#include <memory>
#include <string>
#include <utility>

#include "api/RequestBody.h"
#include "api/Responses.h"
#include "api/concurrency/ETag.h"
#include "api/idempotency/IdempotentRequests.h"
#include "api/pagination/PageJson.h"
#include "api/pagination/PageQuery.h"
#include "features/expenses/api/dto/ExpenseDto.h"
#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/usecases/ExpenseUseCases.h"

namespace tripsplit::expenses {

ExpensesController::ExpensesController(ExpenseUseCases useCases,
                                       std::shared_ptr<api::IdempotentRequests> idempotentRequests)
    : useCases_(std::move(useCases)), idempotentRequests_(std::move(idempotentRequests)) {}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::list(drogon::HttpRequestPtr request,
                                                               std::string tripId) const {
    const auto page = co_await useCases_.list.execute(std::move(tripId), api::PageQuery::fromRequest(request));
    const auto body =
        api::PageJson::toJson(page, "expenses", [](const Expense& expense) { return ExpenseDto::toJson(expense); });

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::create(drogon::HttpRequestPtr request,
                                                                 std::string tripId) const {
    // With an Idempotency-Key, a retry returns the expense created the first time instead of a duplicate
    co_return co_await idempotentRequests_->handle(
        request, [this, request, tripId = std::move(tripId)] { return createFromBody(request, tripId); });
}

// A coroutine of its own rather than a coroutine lambda: its parameters are copied into its frame, so nothing it uses
// can go away while it waits.
drogon::Task<drogon::HttpResponsePtr> ExpensesController::createFromBody(drogon::HttpRequestPtr request,
                                                                         std::string tripId) const {
    const Expense expense =
        co_await useCases_.create.execute(std::move(tripId), ExpenseDto::fromJson(api::requireJsonBody(request)));
    co_return api::makeVersionedResponse(ExpenseDto::toJson(expense), expense.version, drogon::k201Created);
}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::get(drogon::HttpRequestPtr /*request*/, std::string tripId,
                                                              std::string expenseId) const {
    const Expense expense = co_await useCases_.get.execute(std::move(tripId), std::move(expenseId));
    co_return api::makeVersionedResponse(ExpenseDto::toJson(expense), expense.version);
}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::update(drogon::HttpRequestPtr request, std::string tripId,
                                                                 std::string expenseId) const {
    const auto expectedVersion = api::ETag::expectedVersion(request);
    const Expense expense = co_await useCases_.update.execute(
        std::move(tripId), std::move(expenseId), ExpenseDto::fromJson(api::requireJsonBody(request)), expectedVersion);

    co_return api::makeVersionedResponse(ExpenseDto::toJson(expense), expense.version);
}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::remove(drogon::HttpRequestPtr request, std::string tripId,
                                                                 std::string expenseId) const {
    co_await useCases_.remove.execute(std::move(tripId), std::move(expenseId), api::ETag::expectedVersion(request));
    co_return api::makeNoContentResponse();
}

api::openapi::Tag ExpensesController::documentation() {
    using api::openapi::Operation;
    using api::openapi::Schema;
    const std::string expenses = "/api/v1/trips/{tripId}/expenses";
    const std::string expense = expenses + "/{expenseId}";

    return {
        .name = "Expenses",
        .description = "What participants paid for the trip, and how it is split between them",
        .operations =
            {
                Operation::get("listExpenses", expenses, "List the expenses of a trip")
                    .returnsPage<ExpenseDto>("expenses", "Expenses, newest first")
                    .fails({drogon::k404NotFound}),
                Operation::post("createExpense", expenses, "Record an expense")
                    .body<ExpenseDto>()
                    .returns<ExpenseDto>(drogon::k201Created, "The new expense")
                    .versioned()
                    .idempotent()
                    .fails({drogon::k404NotFound}),
                Operation::get("getExpense", expense, "Get an expense")
                    .returns<ExpenseDto>(drogon::k200OK, "The expense")
                    .versioned()
                    .fails({drogon::k404NotFound}),
                Operation::put("updateExpense", expense, "Replace an expense")
                    .body<ExpenseDto>()
                    .returns<ExpenseDto>(drogon::k200OK, "The expense as it is now")
                    .versioned()
                    .conditional()
                    .fails({drogon::k404NotFound}),
                Operation::del("deleteExpense", expense, "Delete an expense")
                    .returnsNothing("Deleted")
                    .conditional()
                    .fails({drogon::k404NotFound}),
            },
    };
}

} // namespace tripsplit::expenses
