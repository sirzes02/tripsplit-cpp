#pragma once

#include <memory>

#include <drogon/HttpController.h>

#include "features/trips/domain/usecases/CreateTripUseCase.h"

namespace tripsplit::trips {

class TripsController : public drogon::HttpController<TripsController, false> {
public:
    explicit TripsController(std::shared_ptr<CreateTripUseCase> createTrip);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(TripsController::create, "/api/v1/trips", drogon::Post);
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> create(drogon::HttpRequestPtr request);

private:
    std::shared_ptr<CreateTripUseCase> createTrip_;
};

} // namespace tripsplit::trips
