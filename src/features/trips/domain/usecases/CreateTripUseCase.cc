#include "features/trips/domain/usecases/CreateTripUseCase.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <utility>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/repositories/TripRepository.h"
#include "shared/errors/ValidationError.h"

namespace tripsplit::trips {

namespace {

bool isBlank(const std::string& text) {
    return std::ranges::all_of(text, [](unsigned char character) { return std::isspace(character) != 0; });
}

} // namespace

CreateTripUseCase::CreateTripUseCase(std::shared_ptr<TripRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<Trip> CreateTripUseCase::execute(NewTrip newTrip) const {
    if (isBlank(newTrip.name)) {
        throw shared::ValidationError("name is required");
    }

    if (isBlank(newTrip.destination)) {
        throw shared::ValidationError("destination is required");
    }

    if (newTrip.endDate < newTrip.startDate) {
        throw shared::ValidationError("endDate must be on or after startDate");
    }

    co_return co_await repository_->create(std::move(newTrip));
}
} // namespace tripsplit::trips
