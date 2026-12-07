#pragma once

#include <memory>
#include <string>

#include <drogon/utils/coroutine.h>

#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class GetTripUseCase {
public:
    explicit GetTripUseCase(std::shared_ptr<TripRepository> repository);

    [[nodiscard]] drogon::Task<Trip> execute(std::string tripId) const;

private:
    std::shared_ptr<TripRepository> repository_;
};

} // namespace tripsplit::trips
