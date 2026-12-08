#pragma once

#include <memory>
#include <string>

#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class DeleteTripUseCase {
public:
    explicit DeleteTripUseCase(std::shared_ptr<TripRepository> repository);

    [[nodiscard]] drogon::Task<> execute(std::string tripId) const;

private:
    std::shared_ptr<TripRepository> repository_;
};

} // namespace tripsplit::trips
