#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class UpdateTripUseCase {
public:
    explicit UpdateTripUseCase(std::shared_ptr<TripRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to overwrite whatever is stored.
    [[nodiscard]] drogon::Task<Trip> execute(std::string tripId, NewTrip changes,
                                             std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<TripRepository> repository_;
};

} // namespace tripsplit::trips
