#include "features/trips/domain/usecases/CreateTripUseCase.h"

#include <memory>
#include <utility>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/repositories/TripRepository.h"
#include "features/trips/domain/validators/TripValidator.h"

namespace tripsplit::trips {

CreateTripUseCase::CreateTripUseCase(std::shared_ptr<TripRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<Trip> CreateTripUseCase::execute(NewTrip newTrip) const {
    NewTrip trip = TripValidator::validate(std::move(newTrip));
    co_return co_await repository_->create(std::move(trip));
}
} // namespace tripsplit::trips
