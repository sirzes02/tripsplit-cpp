#pragma once

#include <memory>

#include <drogon/utils/coroutine.h>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class CreateTripUseCase {
public:
    explicit CreateTripUseCase(std::shared_ptr<TripRepository> repository);

    [[nodiscard]] drogon::Task<Trip> execute(NewTrip newTrip) const;

private:
    std::shared_ptr<TripRepository> repository_;
};

} // namespace tripsplit::trips
