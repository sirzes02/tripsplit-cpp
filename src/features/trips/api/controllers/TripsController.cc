#include "features/trips/api/controllers/TripsController.h"

#include <memory>
#include <string>
#include <utility>

#include "features/trips/api/dto/TripDto.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/GetTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"
#include "shared/errors/ValidationError.h"

namespace tripsplit::trips {

TripsController::TripsController(std::shared_ptr<CreateTripUseCase> createTrip,
                                 std::shared_ptr<ListTripsUseCase> listTrips, std::shared_ptr<GetTripUseCase> getTrip)
    : listTrips_(std::move(listTrips)), createTrip_(std::move(createTrip)), getTrip_(std::move(getTrip)) {}

drogon::Task<drogon::HttpResponsePtr> TripsController::list(drogon::HttpRequestPtr _) {
    const auto trips = co_await listTrips_->execute();
    co_return drogon::HttpResponse::newHttpJsonResponse(TripDto::toJson(trips));
}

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

drogon::Task<drogon::HttpResponsePtr> TripsController::get(drogon::HttpRequestPtr _, std::string tripId) {
    const Trip trip = co_await getTrip_->execute(std::move(tripId));
    co_return drogon::HttpResponse::newHttpJsonResponse(TripDto::toJson(trip));
}

} // namespace tripsplit::trips
