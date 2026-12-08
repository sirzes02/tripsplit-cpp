#include "features/trips/domain/usecases/DeleteTripUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/trips/domain/repositories/TripRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::trips {

DeleteTripUseCase::DeleteTripUseCase(std::shared_ptr<TripRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<> DeleteTripUseCase::execute(std::string tripId, std::optional<std::int64_t> expectedVersion) const {
    const bool removed = co_await repository_->remove(std::move(tripId), expectedVersion);

    if (!removed) {
        throw shared::NotFoundError("trip not found");
    }
}

} // namespace tripsplit::trips
