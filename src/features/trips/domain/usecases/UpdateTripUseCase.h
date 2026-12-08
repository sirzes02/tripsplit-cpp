#pragma once

#include <memory>
#include <string>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class UpdateTripUseCase {
public:
    explicit UpdateTripUseCase(std::shared_ptr<TripRepository> repository);

    [[nodiscard]] drogon::Task<Trip> execute(std::string tripId, NewTrip changes) const;

private:
    std::shared_ptr<TripRepository> repository_;
};

} // namespace tripsplit::trips
