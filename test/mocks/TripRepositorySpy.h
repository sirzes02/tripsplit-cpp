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
    std::vector<Trip> stubbedTrips;

    // Error Injection
    std::optional<std::runtime_error> errorToThrow;

    // Call Counts
    int createCallCount = 0;
    std::optional<NewTrip> lastCreatedTrip;
    int findAllCallCount = 0;
    int findByIdCallCount = 0;
    std::optional<std::string> lastFoundTripId;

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

    drogon::Task<std::vector<Trip>> findAll() override {
        ++findAllCallCount;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedTrips;
    }

    drogon::Task<std::optional<Trip>> findById(std::string tripId) override {
        ++findByIdCallCount;
        lastFoundTripId = tripId;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = std::ranges::find(stubbedTrips, tripId, &Trip::id);

        if (match == stubbedTrips.end()) {
            co_return std::nullopt;
        }

        co_return *match;
    }
};

} // namespace tripsplit::trips
