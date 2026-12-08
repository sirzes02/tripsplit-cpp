#pragma once

#include <chrono>
#include <cstddef>
#include <optional>
#include <stdexcept>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::trips {

class TripRepositorySpy final : public TripRepository {
public:
    // Stubbed Data
    std::string stubbedId = "trip-1";
    std::chrono::sys_seconds stubbedCreatedAt{};
    std::vector<Trip> stubbedTrips;
    shared::Page<Trip> stubbedPage;

    // Error Injection
    std::optional<std::runtime_error> errorToThrow;

    // Call Counts
    int createCallCount = 0;
    std::optional<NewTrip> lastCreatedTrip;
    int findPageCallCount = 0;
    std::optional<std::size_t> lastPageLimit;
    std::optional<shared::Cursor> lastPageAfter;
    int findByIdCallCount = 0;
    std::optional<std::string> lastFoundTripId;
    int updateCallCount = 0;
    std::optional<std::string> lastUpdatedTripId;
    int removeCallCount = 0;
    std::optional<std::string> lastRemovedTripId;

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

    drogon::Task<shared::Page<Trip>> findPage(std::size_t limit, std::optional<shared::Cursor> after) override {
        ++findPageCallCount;
        lastPageLimit = limit;
        lastPageAfter = std::move(after);

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedPage;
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

    drogon::Task<std::optional<Trip>> update(std::string tripId, NewTrip changes) override {
        ++updateCallCount;
        lastUpdatedTripId = tripId;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = std::ranges::find(stubbedTrips, tripId, &Trip::id);

        if (match == stubbedTrips.end()) {
            co_return std::nullopt;
        }

        match->name = std::move(changes.name);
        match->destination = std::move(changes.destination);
        match->startDate = changes.startDate;
        match->endDate = changes.endDate;

        co_return *match;
    }

    drogon::Task<bool> remove(std::string tripId) override {
        ++removeCallCount;
        lastRemovedTripId = tripId;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return std::erase_if(stubbedTrips, [&tripId](const Trip& trip) { return trip.id == tripId; }) > 0;
    }
};

} // namespace tripsplit::trips
