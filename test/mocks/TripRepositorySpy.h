#pragma once

#include <chrono>
#include <optional>
#include <stdexcept>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class TripRepositorySpy final : public TripRepository {
public:
    // Stubbed Data
    std::string stubbedId = "trip-1";
    std::chrono::sys_seconds stubbedCreatedAt{};

    // Error Injection
    std::optional<std::runtime_error> errorToThrow;

    // Call Counts
    int createCallCount = 0;
    std::optional<NewTrip> lastCreatedTrip;

    // TripRepository
    drogon::Task<Trip> create(NewTrip newTrip) override {
        ++createCallCount;
        lastCreatedTrip = newTrip;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return Trip{
            .id = stubbedId,
            .name = newTrip.name,
            .destination = newTrip.destination,
            .startDate = newTrip.startDate,
            .endDate = newTrip.endDate,
            .createdAt = stubbedCreatedAt,
        };
    }
};

} // namespace tripsplit::trips
