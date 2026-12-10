#pragma once

#include <memory>
#include <string>

#include <drogon/HttpController.h>

#include "api/idempotency/IdempotentRequests.h"
#include "api/openapi/Operation.h"
#include "features/expenses/domain/usecases/ExpenseUseCases.h"

namespace tripsplit::expenses {

// Expenses live under their trip: /api/v1/trips/{tripId}/expenses.
class ExpensesController : public drogon::HttpController<ExpensesController, false> {
public:
    ExpensesController(ExpenseUseCases useCases, std::shared_ptr<api::IdempotentRequests> idempotentRequests);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ExpensesController::list, "/api/v1/trips/{tripId}/expenses", drogon::Get);
    ADD_METHOD_TO(ExpensesController::create, "/api/v1/trips/{tripId}/expenses", drogon::Post);
    ADD_METHOD_TO(ExpensesController::get, "/api/v1/trips/{tripId}/expenses/{expenseId}", drogon::Get);
    ADD_METHOD_TO(ExpensesController::update, "/api/v1/trips/{tripId}/expenses/{expenseId}", drogon::Put);
    ADD_METHOD_TO(ExpensesController::remove, "/api/v1/trips/{tripId}/expenses/{expenseId}", drogon::Delete);
    METHOD_LIST_END

    // The OpenAPI description of the routes above (docs/openapi.json); keep it next to METHOD_LIST
    [[nodiscard]] static api::openapi::Tag documentation();

    drogon::Task<drogon::HttpResponsePtr> list(drogon::HttpRequestPtr request, std::string tripId) const;
    drogon::Task<drogon::HttpResponsePtr> create(drogon::HttpRequestPtr request, std::string tripId) const;
    drogon::Task<drogon::HttpResponsePtr> get(drogon::HttpRequestPtr request, std::string tripId,
                                              std::string expenseId) const;
    drogon::Task<drogon::HttpResponsePtr> update(drogon::HttpRequestPtr request, std::string tripId,
                                                 std::string expenseId) const;
    drogon::Task<drogon::HttpResponsePtr> remove(drogon::HttpRequestPtr request, std::string tripId,
                                                 std::string expenseId) const;

private:
    drogon::Task<drogon::HttpResponsePtr> createFromBody(drogon::HttpRequestPtr request, std::string tripId) const;

    ExpenseUseCases useCases_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;
};

} // namespace tripsplit::expenses
