#include "features/trips/domain/models/TripValidator.h"

#include <algorithm>
#include <cctype>
#include <string>

#include "shared/errors/ValidationError.h"

namespace tripsplit::trips {

namespace {

bool isBlank(const std::string& text) {
    return std::ranges::all_of(text, [](unsigned char character) { return std::isspace(character) != 0; });
}

} // namespace

void TripValidator::validate(const NewTrip& trip) {
    if (isBlank(trip.name)) {
        throw shared::ValidationError("name is required");
    }

    if (isBlank(trip.destination)) {
        throw shared::ValidationError("destination is required");
    }

    if (trip.endDate < trip.startDate) {
        throw shared::ValidationError("endDate must be on or after startDate");
    }
}

} // namespace tripsplit::trips
