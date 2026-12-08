#pragma once

#include <memory>
#include <string>

#include <drogon/HttpController.h>

#include "api/idempotency/IdempotentRequests.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/DeleteTripUseCase.h"
#include "features/trips/domain/usecases/GetTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"
#include "features/trips/domain/usecases/UpdateTripUseCase.h"

namespace tripsplit::trips {

class TripsController : public drogon::HttpController<TripsController, false> {
public:
    TripsController(std::shared_ptr<CreateTripUseCase> createTrip, std::shared_ptr<ListTripsUseCase> listTrips,
                    std::shared_ptr<GetTripUseCase> getTrip, std::shared_ptr<UpdateTripUseCase> updateTrip,
                    std::shared_ptr<DeleteTripUseCase> deleteTrip,
                    std::shared_ptr<api::IdempotentRequests> idempotentRequests);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(TripsController::list, "/api/v1/trips", drogon::Get);
    ADD_METHOD_TO(TripsController::create, "/api/v1/trips", drogon::Post);
    ADD_METHOD_TO(TripsController::get, "/api/v1/trips/{tripId}", drogon::Get);
    ADD_METHOD_TO(TripsController::update, "/api/v1/trips/{tripId}", drogon::Put);
    ADD_METHOD_TO(TripsController::remove, "/api/v1/trips/{tripId}", drogon::Delete);
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> list(drogon::HttpRequestPtr request);
    drogon::Task<drogon::HttpResponsePtr> create(drogon::HttpRequestPtr request);
    drogon::Task<drogon::HttpResponsePtr> get(drogon::HttpRequestPtr request, std::string tripId);
    drogon::Task<drogon::HttpResponsePtr> update(drogon::HttpRequestPtr request, std::string tripId);
    drogon::Task<drogon::HttpResponsePtr> remove(drogon::HttpRequestPtr request, std::string tripId);

private:
    std::shared_ptr<ListTripsUseCase> listTrips_;
    std::shared_ptr<CreateTripUseCase> createTrip_;
    std::shared_ptr<GetTripUseCase> getTrip_;
    std::shared_ptr<UpdateTripUseCase> updateTrip_;
    std::shared_ptr<DeleteTripUseCase> deleteTrip_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;
};

} // namespace tripsplit::trips
