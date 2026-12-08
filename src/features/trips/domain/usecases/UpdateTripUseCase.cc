#include "features/trips/domain/usecases/UpdateTripUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"
#include "features/trips/domain/validators/TripValidator.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::trips {

UpdateTripUseCase::UpdateTripUseCase(std::shared_ptr<TripRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<Trip> UpdateTripUseCase::execute(std::string tripId, NewTrip changes,
                                              std::optional<std::int64_t> expectedVersion) const {
    NewTrip validChanges = TripValidator::validate(std::move(changes));

    auto trip = co_await repository_->update(std::move(tripId), std::move(validChanges), expectedVersion);

    if (!trip) {
        throw shared::NotFoundError("trip not found");
    }

    co_return std::move(*trip);
}

} // namespace tripsplit::trips
