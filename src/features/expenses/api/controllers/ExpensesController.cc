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

drogon::Task<drogon::HttpResponsePtr> ExpensesController::list(drogon::HttpRequestPtr request, std::string tripId) {
    const auto page = co_await useCases_.list.execute(std::move(tripId), api::PageQuery::fromRequest(request));
    const auto body =
        api::PageJson::toJson(page, "expenses", [](const Expense& expense) { return ExpenseDto::toJson(expense); });

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::create(drogon::HttpRequestPtr request, std::string tripId) {
    // With an Idempotency-Key, a retry returns the expense created the first time instead of a duplicate
    co_return co_await idempotentRequests_->handle(
        request, [this, request, tripId = std::move(tripId)]() -> drogon::Task<drogon::HttpResponsePtr> {
            const Expense expense =
                co_await useCases_.create.execute(tripId, ExpenseDto::fromJson(api::requireJsonBody(request)));
            co_return api::makeVersionedResponse(ExpenseDto::toJson(expense), expense.version, drogon::k201Created);
        });
}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::get(drogon::HttpRequestPtr /*request*/, std::string tripId,
                                                              std::string expenseId) {
    const Expense expense = co_await useCases_.get.execute(std::move(tripId), std::move(expenseId));
    co_return api::makeVersionedResponse(ExpenseDto::toJson(expense), expense.version);
}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::update(drogon::HttpRequestPtr request, std::string tripId,
                                                                 std::string expenseId) {
    const auto expectedVersion = api::ETag::expectedVersion(request);
    const Expense expense = co_await useCases_.update.execute(
        std::move(tripId), std::move(expenseId), ExpenseDto::fromJson(api::requireJsonBody(request)), expectedVersion);

    co_return api::makeVersionedResponse(ExpenseDto::toJson(expense), expense.version);
}

drogon::Task<drogon::HttpResponsePtr> ExpensesController::remove(drogon::HttpRequestPtr request, std::string tripId,
                                                                 std::string expenseId) {
    co_await useCases_.remove.execute(std::move(tripId), std::move(expenseId), api::ETag::expectedVersion(request));
    co_return api::makeNoContentResponse();
}

} // namespace tripsplit::expenses
