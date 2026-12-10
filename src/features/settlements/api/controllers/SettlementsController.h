#pragma once

#include <memory>
#include <string>

#include <drogon/HttpController.h>

#include "api/idempotency/IdempotentRequests.h"
#include "api/openapi/Operation.h"
#include "features/settlements/domain/usecases/SettlementUseCases.h"

namespace tripsplit::settlements {

// Settlements live under their trip: /api/v1/trips/{tripId}/settlements.
class SettlementsController : public drogon::HttpController<SettlementsController, false> {
public:
    SettlementsController(SettlementUseCases useCases, std::shared_ptr<api::IdempotentRequests> idempotentRequests);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(SettlementsController::list, "/api/v1/trips/{tripId}/settlements", drogon::Get);
    ADD_METHOD_TO(SettlementsController::create, "/api/v1/trips/{tripId}/settlements", drogon::Post);
    ADD_METHOD_TO(SettlementsController::get, "/api/v1/trips/{tripId}/settlements/{settlementId}", drogon::Get);
    ADD_METHOD_TO(SettlementsController::update, "/api/v1/trips/{tripId}/settlements/{settlementId}", drogon::Put);
    ADD_METHOD_TO(SettlementsController::remove, "/api/v1/trips/{tripId}/settlements/{settlementId}", drogon::Delete);
    METHOD_LIST_END

    // The OpenAPI description of the routes above (docs/openapi.json); keep it next to METHOD_LIST
    [[nodiscard]] static api::openapi::Tag documentation();

    drogon::Task<drogon::HttpResponsePtr> list(drogon::HttpRequestPtr request, std::string tripId) const;
    drogon::Task<drogon::HttpResponsePtr> create(drogon::HttpRequestPtr request, std::string tripId) const;
    drogon::Task<drogon::HttpResponsePtr> get(drogon::HttpRequestPtr request, std::string tripId,
                                              std::string settlementId) const;
    drogon::Task<drogon::HttpResponsePtr> update(drogon::HttpRequestPtr request, std::string tripId,
                                                 std::string settlementId) const;
    drogon::Task<drogon::HttpResponsePtr> remove(drogon::HttpRequestPtr request, std::string tripId,
                                                 std::string settlementId) const;

private:
    drogon::Task<drogon::HttpResponsePtr> createFromBody(drogon::HttpRequestPtr request, std::string tripId) const;

    SettlementUseCases useCases_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;
};

} // namespace tripsplit::settlements
