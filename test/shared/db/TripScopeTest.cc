#include "shared/db/TripScope.h"

#include <string>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "Participants.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "support/TestDatabase.h"

// Integration tests against the real schema (see test_main.cc).

namespace {

using tripsplit::shared::inTrip;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::requireParticipantsOfTrip;
using tripsplit::shared::requireTrip;
using tripsplit::shared::tripExists;
using tripsplit::shared::ValidationError;
using tripsplit::testsupport::clearTable;
using tripsplit::testsupport::insertParticipant;
using tripsplit::testsupport::insertTrip;
using tripsplit::testsupport::testDbClient;

constexpr auto kMessage = "must be participants of the trip";

// trip-1 with Ana and Luis, trip-2 with a participant of its own
void seed() {
    clearTable("trips");
    insertTrip("trip-1");
    insertTrip("trip-2");
    insertParticipant("ana", "trip-1");
    insertParticipant("luis", "trip-1");
    insertParticipant("stranger", "trip-2");
}

} // namespace

DROGON_TEST(TripScopeInTripScopesByTheTripIdColumn) {
    const auto scope = inTrip<drogon_model::sqlite3::Participants>("trip-1");

    CHECK(scope.column == "trip_id");
    CHECK(scope.value == "trip-1");
}

DROGON_TEST(TripScopeTripExists) {
    seed();

    CHECK(drogon::sync_wait(tripExists(testDbClient(), "trip-1")));
    CHECK(!drogon::sync_wait(tripExists(testDbClient(), "missing-trip")));
}

DROGON_TEST(TripScopeRequireTripThrowsNotFoundForUnknownTrip) {
    seed();

    CHECK_NOTHROW(drogon::sync_wait(requireTrip(testDbClient(), "trip-1")));
    CHECK_THROWS_AS(drogon::sync_wait(requireTrip(testDbClient(), "missing-trip")), NotFoundError);
}

DROGON_TEST(TripScopeRequireParticipantsOfTripAcceptsParticipantsOfTheTrip) {
    seed();

    CHECK_NOTHROW(drogon::sync_wait(requireParticipantsOfTrip(testDbClient(), "trip-1", {"ana", "luis"}, kMessage)));
    CHECK_NOTHROW(drogon::sync_wait(requireParticipantsOfTrip(testDbClient(), "trip-1", {"ana"}, kMessage)));
}

DROGON_TEST(TripScopeRequireParticipantsOfTripRejectsOthersWithTheGivenMessage) {
    seed();

    for (const char* participantId : {"stranger", "does-not-exist"}) {
        try {
            drogon::sync_wait(requireParticipantsOfTrip(testDbClient(), "trip-1", {"ana", participantId}, kMessage));
            CHECK(false); // must have thrown
        } catch (const ValidationError& error) {
            CHECK(std::string(error.what()) == kMessage);
        }
    }
}
