#include "features/trips/api/controllers/TripsController.h"

#include <memory>
#include <utility>

#include "features/trips/api/dto/TripDto.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "shared/errors/ValidationError.h"

namespace tripsplit::trips {

TripsController::TripsController(std::shared_ptr<CreateTripUseCase> createTrip) : createTrip_(std::move(createTrip)) {}

drogon::Task<drogon::HttpResponsePtr> TripsController::create(drogon::HttpRequestPtr request) {
    const auto json = request->getJsonObject();

    if (!json) {
        throw shared::ValidationError("body must be valid json");
    }

    const Trip trip = co_await createTrip_->execute(TripDto::fromJson(*json));
    auto response = drogon::HttpResponse::newHttpJsonResponse(TripDto::toJson(trip));

    response->setStatusCode(drogon::k201Created);
    co_return response;
}

} // namespace tripsplit::trips
