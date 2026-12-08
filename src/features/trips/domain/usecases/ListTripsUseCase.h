#pragma once

#include <memory>

#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"
#include "shared/pagination/Page.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::trips {

class ListTripsUseCase {
public:
    explicit ListTripsUseCase(std::shared_ptr<TripRepository> repository);

    // Throws shared::ValidationError when the requested limit is out of range (see PageRequest).
    [[nodiscard]] drogon::Task<shared::Page<Trip>> execute(shared::PageRequest request) const;

private:
    std::shared_ptr<TripRepository> repository_;
};

} // namespace tripsplit::trips
