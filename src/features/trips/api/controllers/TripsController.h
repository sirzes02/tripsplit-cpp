#pragma once

#include <memory>
#include <string>

#include <drogon/HttpController.h>

#include "api/idempotency/IdempotentRequests.h"
#include "api/openapi/Operation.h"
#include "features/trips/domain/usecases/TripUseCases.h"

namespace tripsplit::trips {

class TripsController : public drogon::HttpController<TripsController, false> {
public:
    TripsController(TripUseCases useCases, std::shared_ptr<api::IdempotentRequests> idempotentRequests);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(TripsController::list, "/api/v1/trips", drogon::Get);
    ADD_METHOD_TO(TripsController::create, "/api/v1/trips", drogon::Post);
    ADD_METHOD_TO(TripsController::get, "/api/v1/trips/{tripId}", drogon::Get);
    ADD_METHOD_TO(TripsController::update, "/api/v1/trips/{tripId}", drogon::Put);
    ADD_METHOD_TO(TripsController::remove, "/api/v1/trips/{tripId}", drogon::Delete);
    METHOD_LIST_END

    // The OpenAPI description of the routes above (docs/openapi.json); keep it next to METHOD_LIST
    [[nodiscard]] static api::openapi::Tag documentation();

    drogon::Task<drogon::HttpResponsePtr> list(drogon::HttpRequestPtr request) const;
    drogon::Task<drogon::HttpResponsePtr> create(drogon::HttpRequestPtr request) const;
    drogon::Task<drogon::HttpResponsePtr> get(drogon::HttpRequestPtr request, std::string tripId) const;
    drogon::Task<drogon::HttpResponsePtr> update(drogon::HttpRequestPtr request, std::string tripId) const;
    drogon::Task<drogon::HttpResponsePtr> remove(drogon::HttpRequestPtr request, std::string tripId) const;

private:
    drogon::Task<drogon::HttpResponsePtr> createFromBody(drogon::HttpRequestPtr request) const;

    TripUseCases useCases_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;
};

} // namespace tripsplit::trips
