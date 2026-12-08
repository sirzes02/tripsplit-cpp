#include "features/trips/domain/validators/TripValidator.h"

#include <utility>

#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"
#include "shared/validation/RequiredText.h"

namespace tripsplit::trips {

NewTrip TripValidator::validate(NewTrip trip) {
    trip.name = shared::trim(trip.name);
    trip.destination = shared::trim(trip.destination);

    shared::requireText("name", trip.name, kMaxTextLength);
    shared::requireText("destination", trip.destination, kMaxTextLength);

    if (trip.endDate < trip.startDate) {
        throw shared::ValidationError("endDate must be on or after startDate");
    }

    return trip;
}

} // namespace tripsplit::trips
