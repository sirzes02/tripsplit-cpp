#pragma once

#include <optional>
#include <string>
#include <vector>

#include <drogon/utils/coroutine.h>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"

namespace tripsplit::trips {

class TripRepository {
public:
    virtual ~TripRepository() = default;

    virtual drogon::Task<Trip> create(NewTrip newTrip) = 0;
    virtual drogon::Task<std::vector<Trip>> findAll() = 0;
    virtual drogon::Task<std::optional<Trip>> findById(std::string tripId) = 0;
    virtual drogon::Task<std::optional<Trip>> update(std::string tripId, NewTrip changes) = 0;
    virtual drogon::Task<bool> remove(std::string tripId) = 0;
};

} // namespace tripsplit::trips
