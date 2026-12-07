#pragma once

#include <memory>
#include <string>

#include <drogon/HttpController.h>

#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/GetTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"

namespace tripsplit::trips {

class TripsController : public drogon::HttpController<TripsController, false> {
public:
    TripsController(std::shared_ptr<CreateTripUseCase> createTrip, std::shared_ptr<ListTripsUseCase> listTrips,
                    std::shared_ptr<GetTripUseCase> getTrip);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(TripsController::list, "/api/v1/trips", drogon::Get);
    ADD_METHOD_TO(TripsController::create, "/api/v1/trips", drogon::Post);
    ADD_METHOD_TO(TripsController::get, "/api/v1/trips/{tripId}", drogon::Get);
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> list(drogon::HttpRequestPtr request);
    drogon::Task<drogon::HttpResponsePtr> create(drogon::HttpRequestPtr request);
    drogon::Task<drogon::HttpResponsePtr> get(drogon::HttpRequestPtr request, std::string tripId);

private:
    std::shared_ptr<ListTripsUseCase> listTrips_;
    std::shared_ptr<CreateTripUseCase> createTrip_;
    std::shared_ptr<GetTripUseCase> getTrip_;
};

} // namespace tripsplit::trips
