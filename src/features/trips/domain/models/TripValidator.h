#pragma once

#include "features/trips/domain/models/NewTrip.h"

namespace tripsplit::trips {

struct TripValidator {
    // Throws shared::ValidationError when the trip breaks a business rule.
    static void validate(const NewTrip& trip);
};

} // namespace tripsplit::trips
