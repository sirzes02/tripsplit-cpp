#pragma once

#include <cstddef>

#include "features/trips/domain/models/NewTrip.h"

namespace tripsplit::trips {

struct TripValidator {
    static constexpr std::size_t kMaxTextLength = 64; // characters, not bytes

    // Returns the trip ready to store: name and destination without surrounding whitespace.
    // Throws shared::ValidationError when the trip breaks a business rule.
    [[nodiscard]] static NewTrip validate(NewTrip trip);
};

} // namespace tripsplit::trips
