#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class DeleteTripUseCase {
public:
    explicit DeleteTripUseCase(std::shared_ptr<TripRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to delete whatever is stored.
    [[nodiscard]] drogon::Task<> execute(std::string tripId, std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<TripRepository> repository_;
};

} // namespace tripsplit::trips
