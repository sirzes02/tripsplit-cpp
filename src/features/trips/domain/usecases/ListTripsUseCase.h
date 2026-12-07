#pragma once

#include <memory>
#include <vector>

#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class ListTripsUseCase {
public:
    explicit ListTripsUseCase(std::shared_ptr<TripRepository> respository);

    [[nodiscard]] drogon::Task<std::vector<Trip>> execute() const;

private:
    std::shared_ptr<TripRepository> repository_;
};

} // namespace tripsplit::trips
