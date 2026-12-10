#include "features/trips/api/controllers/TripsController.h"

#include <memory>
#include <string>
#include <utility>

#include "api/RequestBody.h"
#include "api/Responses.h"
#include "api/concurrency/ETag.h"
#include "api/pagination/PageJson.h"
#include "api/pagination/PageQuery.h"
#include "features/trips/api/dto/TripDto.h"
#include "features/trips/domain/usecases/TripUseCases.h"

namespace tripsplit::trips {

TripsController::TripsController(TripUseCases useCases, std::shared_ptr<api::IdempotentRequests> idempotentRequests)
    : useCases_(std::move(useCases)), idempotentRequests_(std::move(idempotentRequests)) {}

drogon::Task<drogon::HttpResponsePtr> TripsController::list(drogon::HttpRequestPtr request) const {
    const auto page = co_await useCases_.list.execute(api::PageQuery::fromRequest(request));
    const auto body = api::PageJson::toJson(page, "trips", [](const Trip& trip) { return TripDto::toJson(trip); });

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> TripsController::create(drogon::HttpRequestPtr request) const {
    // With an Idempotency-Key, a retry returns the trip created the first time instead of creating another one
    co_return co_await idempotentRequests_->handle(request, [this, request] { return createFromBody(request); });
}

// A coroutine of its own rather than a coroutine lambda: its parameters are copied into its frame, so nothing it uses
// can go away while it waits.
drogon::Task<drogon::HttpResponsePtr> TripsController::createFromBody(drogon::HttpRequestPtr request) const {
    const Trip trip = co_await useCases_.create.execute(TripDto::fromJson(api::requireJsonBody(request)));
    co_return api::makeVersionedResponse(TripDto::toJson(trip), trip.version, drogon::k201Created);
}

drogon::Task<drogon::HttpResponsePtr> TripsController::get(drogon::HttpRequestPtr /*request*/,
                                                           std::string tripId) const {
    const Trip trip = co_await useCases_.get.execute(std::move(tripId));
    co_return api::makeVersionedResponse(TripDto::toJson(trip), trip.version);
}

drogon::Task<drogon::HttpResponsePtr> TripsController::update(drogon::HttpRequestPtr request,
                                                              std::string tripId) const {
    const auto expectedVersion = api::ETag::expectedVersion(request);
    const Trip trip = co_await useCases_.update.execute(
        std::move(tripId), TripDto::fromJson(api::requireJsonBody(request)), expectedVersion);

    co_return api::makeVersionedResponse(TripDto::toJson(trip), trip.version);
}

drogon::Task<drogon::HttpResponsePtr> TripsController::remove(drogon::HttpRequestPtr request,
                                                              std::string tripId) const {
    co_await useCases_.remove.execute(std::move(tripId), api::ETag::expectedVersion(request));
    co_return api::makeNoContentResponse();
}

api::openapi::Tag TripsController::documentation() {
    using api::openapi::Operation;
    using api::openapi::Schema;
    const std::string trips = "/api/v1/trips";
    const std::string trip = trips + "/{tripId}";

    return {
        .name = "Trips",
        .description = "A trip groups its participants, expenses and settlements",
        .operations =
            {
                Operation::get("listTrips", trips, "List trips").returnsPage<TripDto>("trips", "Trips, newest first"),
                Operation::post("createTrip", trips, "Create a trip")
                    .body<TripDto>()
                    .returns<TripDto>(drogon::k201Created, "The new trip")
                    .versioned()
                    .idempotent(),
                Operation::get("getTrip", trip, "Get a trip")
                    .returns<TripDto>(drogon::k200OK, "The trip")
                    .versioned()
                    .fails({drogon::k404NotFound}),
                Operation::put("updateTrip", trip, "Replace a trip")
                    .body<TripDto>()
                    .returns<TripDto>(drogon::k200OK, "The trip as it is now")
                    .versioned()
                    .conditional()
                    .fails({drogon::k404NotFound}),
                Operation::del("deleteTrip", trip, "Delete a trip")
                    .describe("Also deletes its participants, expenses and settlements.")
                    .returnsNothing("Deleted")
                    .conditional()
                    .fails({drogon::k404NotFound}),
            },
    };
}

} // namespace tripsplit::trips
