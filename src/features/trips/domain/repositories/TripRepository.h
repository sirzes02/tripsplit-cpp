#pragma once

#include <drogon/utils/coroutine.h>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/models/Trip.h"

namespace tripsplit::trips {

class TripRepository {
public:
    virtual ~TripRepository() = default;

    virtual drogon::Task<Trip> create(NewTrip newTrip) = 0;
};

} // namespace tripsplit::trips
