#include "features/trips/domain/usecases/GetTripUseCase.h"

#include <utility>

#include "shared/errors/NotFoundError.h"

namespace tripsplit::trips {

GetTripUseCase::GetTripUseCase(std::shared_ptr<TripRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<Trip> GetTripUseCase::execute(std::string tripId) const {
    auto trip = co_await repository_->findById(std::move(tripId));

    if (!trip) {
        throw shared::NotFoundError("trip not found");
    }

    co_return std::move(*trip);
}

} // namespace tripsplit::trips
