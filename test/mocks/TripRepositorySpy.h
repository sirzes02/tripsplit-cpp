#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"
#include "mocks/RepositorySpyBase.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::trips {

// Trips do not belong to a trip: every call passes std::nullopt as the tripId of RepositorySpyBase.
class TripRepositorySpy final : public TripRepository, public testsupport::RepositorySpyBase<Trip, NewTrip> {
public:
    TripRepositorySpy() : RepositorySpyBase("trip-1") {}

    // TripRepository
    drogon::Task<Trip> create(NewTrip newTrip) override { co_return recordCreate(std::nullopt, std::move(newTrip)); }

    drogon::Task<shared::Page<Trip>> findPage(std::size_t limit, std::optional<shared::Cursor> after) override {
        co_return recordFindPage(std::nullopt, limit, std::move(after));
    }

    drogon::Task<std::optional<Trip>> findById(std::string tripId) override {
        co_return recordFindById(std::nullopt, tripId);
    }

    drogon::Task<std::optional<Trip>> update(std::string tripId, NewTrip changes,
                                             std::optional<std::int64_t> expectedVersion) override {
        co_return recordUpdate(std::nullopt, tripId, std::move(changes), expectedVersion);
    }

    drogon::Task<bool> remove(std::string tripId, std::optional<std::int64_t> expectedVersion) override {
        co_return recordRemove(std::nullopt, tripId, expectedVersion);
    }

protected:
    Trip makeEntity(const TripId& /*tripId*/, NewTrip newTrip) const override {
        return Trip{
            .id = stubbedId,
            .name = std::move(newTrip.name),
            .destination = std::move(newTrip.destination),
            .startDate = newTrip.startDate,
            .endDate = newTrip.endDate,
            .createdAt = stubbedCreatedAt,
            .updatedAt = stubbedCreatedAt,
            .version = 1,
        };
    }

    void applyChanges(Trip& trip, NewTrip changes) const override {
        trip.name = std::move(changes.name);
        trip.destination = std::move(changes.destination);
        trip.startDate = changes.startDate;
        trip.endDate = changes.endDate;
    }
};

} // namespace tripsplit::trips
