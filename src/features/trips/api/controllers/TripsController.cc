#include "features/trips/api/controllers/TripsController.h"

#include <memory>
#include <string>
#include <utility>

#include "api/pagination/PageJson.h"
#include "api/pagination/PageQuery.h"
#include "features/trips/api/dto/TripDto.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/DeleteTripUseCase.h"
#include "features/trips/domain/usecases/GetTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"
#include "features/trips/domain/usecases/UpdateTripUseCase.h"
#include "shared/errors/ValidationError.h"

namespace tripsplit::trips {

namespace {

const Json::Value& requireJsonBody(const drogon::HttpRequestPtr& request) {
    const auto& json = request->getJsonObject();

    if (!json) {
        throw shared::ValidationError("body must be valid JSON");
    }

    return *json;
}

} // namespace

TripsController::TripsController(std::shared_ptr<CreateTripUseCase> createTrip,
                                 std::shared_ptr<ListTripsUseCase> listTrips, std::shared_ptr<GetTripUseCase> getTrip,
                                 std::shared_ptr<UpdateTripUseCase> updateTrip,
                                 std::shared_ptr<DeleteTripUseCase> deleteTrip)
    : listTrips_(std::move(listTrips)), createTrip_(std::move(createTrip)), getTrip_(std::move(getTrip)),
      updateTrip_(std::move(updateTrip)), deleteTrip_(std::move(deleteTrip)) {}

drogon::Task<drogon::HttpResponsePtr> TripsController::list(drogon::HttpRequestPtr request) {
    const auto page = co_await listTrips_->execute(api::PageQuery::fromRequest(request));
    const auto body = api::PageJson::toJson(page, "trips", [](const Trip& trip) { return TripDto::toJson(trip); });

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> TripsController::create(drogon::HttpRequestPtr request) {
    const Trip trip = co_await createTrip_->execute(TripDto::fromJson(requireJsonBody(request)));
    auto response = drogon::HttpResponse::newHttpJsonResponse(TripDto::toJson(trip));

    response->setStatusCode(drogon::k201Created);
    co_return response;
}

drogon::Task<drogon::HttpResponsePtr> TripsController::get(drogon::HttpRequestPtr _, std::string tripId) {
    const Trip trip = co_await getTrip_->execute(std::move(tripId));
    co_return drogon::HttpResponse::newHttpJsonResponse(TripDto::toJson(trip));
}

drogon::Task<drogon::HttpResponsePtr> TripsController::update(drogon::HttpRequestPtr request, std::string tripId) {
    const Trip trip = co_await updateTrip_->execute(std::move(tripId), TripDto::fromJson(requireJsonBody(request)));

    co_return drogon::HttpResponse::newHttpJsonResponse(TripDto::toJson(trip));
}

drogon::Task<drogon::HttpResponsePtr> TripsController::remove(drogon::HttpRequestPtr _, std::string tripId) {
    co_await deleteTrip_->execute(std::move(tripId));

    auto response = drogon::HttpResponse::newHttpResponse();
    response->setStatusCode(drogon::k204NoContent);

    co_return response;
}

} // namespace tripsplit::trips
