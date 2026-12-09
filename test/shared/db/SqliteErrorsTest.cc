#include "shared/db/SqliteErrors.h"

#include <drogon/drogon_test.h>
#include <drogon/orm/Exception.h>

namespace {

using drogon::orm::Failure;
using tripsplit::shared::isForeignKeyViolation;
using tripsplit::shared::isUniqueViolation;

} // namespace

DROGON_TEST(SqliteErrorsRecognizesUniqueViolationOfTheGivenColumns) {
    const Failure error("UNIQUE constraint failed: participants.trip_id, participants.email");

    CHECK(isUniqueViolation(error, "participants.trip_id, participants.email"));
    CHECK(!isUniqueViolation(error, "trips.name"));
    CHECK(!isForeignKeyViolation(error));
}

DROGON_TEST(SqliteErrorsRecognizesForeignKeyViolation) {
    const Failure error("FOREIGN KEY constraint failed");

    CHECK(isForeignKeyViolation(error));
    CHECK(!isUniqueViolation(error, "participants.trip_id, participants.email"));
}

DROGON_TEST(SqliteErrorsIgnoresOtherErrors) {
    const Failure error("database is locked");

    CHECK(!isForeignKeyViolation(error));
    CHECK(!isUniqueViolation(error, "participants.trip_id, participants.email"));
}
