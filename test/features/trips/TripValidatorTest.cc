#include "features/trips/domain/validators/TripValidator.h"

#include <cstddef>
#include <string>

#include <drogon/drogon_test.h>

#include "shared/errors/ValidationError.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::ValidationError;
using tripsplit::trips::TripValidator;
using tripsplit::trips::testdata::date;
using tripsplit::trips::testdata::makeNewTrip;

std::string repeat(const std::string& text, std::size_t times) {
    std::string result;

    for (std::size_t index = 0; index < times; ++index) {
        result += text;
    }

    return result;
}

} // namespace

// validate

DROGON_TEST(TripValidatorTrimsTextFields) {
    auto newTrip = makeNewTrip();
    newTrip.name = "  Beach trip ";
    newTrip.destination = "\tCartagena\n";

    const auto trip = TripValidator::validate(newTrip);

    CHECK(trip.name == "Beach trip");
    CHECK(trip.destination == "Cartagena");
}

DROGON_TEST(TripValidatorAcceptsMaxLengthCountedInCharacters) {
    auto newTrip = makeNewTrip();
    newTrip.name = repeat("á", TripValidator::kMaxTextLength); // 64 characters, 128 bytes

    CHECK_NOTHROW((void)TripValidator::validate(newTrip));
}

DROGON_TEST(TripValidatorRejectsTextLongerThanMax) {
    auto newTrip = makeNewTrip();
    newTrip.destination = repeat("a", TripValidator::kMaxTextLength + 1);

    CHECK_THROWS_AS((void)TripValidator::validate(newTrip), ValidationError);
}

DROGON_TEST(TripValidatorChecksLengthAfterTrimming) {
    auto newTrip = makeNewTrip();
    newTrip.name = "   " + repeat("a", TripValidator::kMaxTextLength) + "   ";

    CHECK_NOTHROW((void)TripValidator::validate(newTrip));
}

DROGON_TEST(TripValidatorRejectsBlankName) {
    auto newTrip = makeNewTrip();
    newTrip.name = " \t ";

    CHECK_THROWS_AS((void)TripValidator::validate(newTrip), ValidationError);
}

DROGON_TEST(TripValidatorRejectsEndDateBeforeStartDate) {
    auto newTrip = makeNewTrip();
    newTrip.endDate = date(2027, 1, 5);

    CHECK_THROWS_AS((void)TripValidator::validate(newTrip), ValidationError);
}
