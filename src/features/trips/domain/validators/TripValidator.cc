#include "features/trips/domain/validators/TripValidator.h"

#include <string>
#include <utility>

#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"

namespace tripsplit::trips {

namespace {

void validateText(const std::string& field, const std::string& value) {
    if (value.empty()) {
        throw shared::ValidationError(field + " is required");
    }

    if (shared::characterCount(value) > TripValidator::kMaxTextLength) {
        throw shared::ValidationError(field + " must be at most " + std::to_string(TripValidator::kMaxTextLength) +
                                      " characters");
    }
}

} // namespace

NewTrip TripValidator::validate(NewTrip trip) {
    trip.name = shared::trim(trip.name);
    trip.destination = shared::trim(trip.destination);

    validateText("name", trip.name);
    validateText("destination", trip.destination);

    if (trip.endDate < trip.startDate) {
        throw shared::ValidationError("endDate must be on or after startDate");
    }

    return trip;
}

} // namespace tripsplit::trips
