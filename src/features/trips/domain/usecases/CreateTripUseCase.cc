#include "features/trips/domain/usecases/CreateTripUseCase.h"

#include <memory>
#include <utility>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/TripValidator.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

CreateTripUseCase::CreateTripUseCase(std::shared_ptr<TripRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<Trip> CreateTripUseCase::execute(NewTrip newTrip) const {
    TripValidator::validate(newTrip);
    co_return co_await repository_->create(std::move(newTrip));
}
} // namespace tripsplit::trips
