#include "features/participants/data/repositories/SqliteParticipantRepository.h"

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "shared/errors/ConflictError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/ids/UuidV7Generator.h"
#include "support/FixedClock.h"
#include "support/ParticipantTestData.h"
#include "support/TestDatabase.h"

// Integration tests: SqliteParticipantRepository and ParticipantMapper against the real schema (see test_main.cc).

namespace {

using tripsplit::participants::NewParticipant;
using tripsplit::participants::SqliteParticipantRepository;
using tripsplit::participants::testdata::kTripId;
using tripsplit::participants::testdata::makeNewParticipant;
using tripsplit::shared::ConflictError;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::UuidV7Generator;
using tripsplit::shared::VersionConflictError;
using tripsplit::testsupport::clearTable;
using tripsplit::testsupport::FixedClock;
using tripsplit::testsupport::insertParticipant;
using tripsplit::testsupport::insertTrip;
using tripsplit::testsupport::kNow;
using tripsplit::testsupport::kTestDbClientName;
using tripsplit::testsupport::testDbClient;

constexpr auto kOtherTripId = "trip-2";

// Starts each test with two empty trips. Deleting the trips also deletes their participants (ON DELETE CASCADE).
SqliteParticipantRepository makeRepository(std::shared_ptr<FixedClock> clock = std::make_shared<FixedClock>(kNow)) {
    clearTable("trips");
    insertTrip(kTripId);
    insertTrip(kOtherTripId);
    return SqliteParticipantRepository(std::move(clock), std::make_shared<UuidV7Generator>(), kTestDbClientName);
}

NewParticipant makeChanges() {
    return NewParticipant{.name = "Ana Gómez", .email = "ana.gomez@example.com"};
}

} // namespace

// create

DROGON_TEST(SqliteParticipantRepositoryCreateStoresParticipantWithGeneratedIdAndClockTime) {
    auto repository = makeRepository();

    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));

    CHECK(!created.id.empty());
    CHECK(created.tripId == kTripId);
    CHECK(created.createdAt == kNow);
    CHECK(created.updatedAt == kNow);
    CHECK(created.version == 1);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->name == "Ana");
    CHECK(stored->email == "ana@example.com");
    CHECK(stored->version == 1);
}

DROGON_TEST(SqliteParticipantRepositoryCreateStoresMissingEmailAsNull) {
    auto repository = makeRepository();

    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant(std::nullopt)));

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(!stored->email.has_value());
}

DROGON_TEST(SqliteParticipantRepositoryCreateThrowsNotFoundForUnknownTrip) {
    auto repository = makeRepository();

    CHECK_THROWS_AS(drogon::sync_wait(repository.create("missing-trip", makeNewParticipant())), NotFoundError);
}

DROGON_TEST(SqliteParticipantRepositoryCreateRejectsTakenEmailInTheSameTripIgnoringCase) {
    auto repository = makeRepository();
    (void)drogon::sync_wait(repository.create(kTripId, makeNewParticipant("ana@example.com")));

    CHECK_THROWS_AS(drogon::sync_wait(repository.create(kTripId, makeNewParticipant("ana@example.com"))),
                    ConflictError);
    CHECK_THROWS_AS(drogon::sync_wait(repository.create(kTripId, makeNewParticipant("ANA@Example.com"))),
                    ConflictError);
}

DROGON_TEST(SqliteParticipantRepositoryCreateAllowsSameEmailInAnotherTrip) {
    auto repository = makeRepository();
    (void)drogon::sync_wait(repository.create(kTripId, makeNewParticipant("ana@example.com")));

    CHECK_NOTHROW(drogon::sync_wait(repository.create(kOtherTripId, makeNewParticipant("ana@example.com"))));
}

DROGON_TEST(SqliteParticipantRepositoryCreateAllowsManyParticipantsWithoutEmail) {
    auto repository = makeRepository();
    (void)drogon::sync_wait(repository.create(kTripId, makeNewParticipant(std::nullopt)));

    CHECK_NOTHROW(drogon::sync_wait(repository.create(kTripId, makeNewParticipant(std::nullopt))));
}

// tripExists

DROGON_TEST(SqliteParticipantRepositoryTripExists) {
    auto repository = makeRepository();

    CHECK(drogon::sync_wait(repository.tripExists(kTripId)));
    CHECK(!drogon::sync_wait(repository.tripExists("missing-trip")));
}

// findPage

DROGON_TEST(SqliteParticipantRepositoryFindPageReturnsNewestFirstWithCursor) {
    auto repository = makeRepository();
    insertParticipant("participant-1", kTripId, "2026-01-01T10:00:00Z");
    insertParticipant("participant-3", kTripId, "2026-03-01T10:00:00Z");
    insertParticipant("participant-2", kTripId, "2026-02-01T10:00:00Z");

    const auto first = drogon::sync_wait(repository.findPage(kTripId, 2, std::nullopt));

    REQUIRE(first.items.size() == 2);
    CHECK(first.items[0].id == "participant-3");
    CHECK(first.items[1].id == "participant-2");
    REQUIRE(first.nextCursor.has_value());

    const auto second = drogon::sync_wait(repository.findPage(kTripId, 2, first.nextCursor));

    REQUIRE(second.items.size() == 1);
    CHECK(second.items[0].id == "participant-1");
    CHECK(!second.nextCursor.has_value());
}

DROGON_TEST(SqliteParticipantRepositoryFindPageOnlyReturnsParticipantsOfTheTrip) {
    auto repository = makeRepository();
    insertParticipant("participant-1", kTripId, "2026-01-01T10:00:00Z");
    insertParticipant("participant-2", kOtherTripId, "2026-02-01T10:00:00Z");
    insertParticipant("participant-3", kOtherTripId, "2025-12-01T10:00:00Z");

    const auto page = drogon::sync_wait(repository.findPage(kTripId, 10, std::nullopt));

    REQUIRE(page.items.size() == 1);
    CHECK(page.items[0].id == "participant-1");
    CHECK(!page.nextCursor.has_value());
}

// findById

DROGON_TEST(SqliteParticipantRepositoryFindByIdReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.findById(kTripId, "does-not-exist")).has_value());
}

DROGON_TEST(SqliteParticipantRepositoryFindByIdReturnsNulloptForParticipantOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));

    CHECK(!drogon::sync_wait(repository.findById(kOtherTripId, created.id)).has_value());
}

// update

DROGON_TEST(SqliteParticipantRepositoryUpdateReplacesFieldsAndBumpsVersion) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto repository = makeRepository(clock);
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));
    clock->advance(std::chrono::minutes{5});

    const auto updated = drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), 1));

    REQUIRE(updated.has_value());
    CHECK(updated->name == "Ana Gómez");
    CHECK(updated->email == "ana.gomez@example.com");
    CHECK(updated->createdAt == created.createdAt);
    CHECK(updated->updatedAt == kNow + std::chrono::minutes{5});
    CHECK(updated->version == 2);
}

DROGON_TEST(SqliteParticipantRepositoryUpdateCanClearEmail) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));

    const auto updated =
        drogon::sync_wait(repository.update(kTripId, created.id, makeNewParticipant(std::nullopt), std::nullopt));

    REQUIRE(updated.has_value());
    CHECK(!updated->email.has_value());
}

DROGON_TEST(SqliteParticipantRepositoryUpdateKeepsOwnEmail) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));

    CHECK_NOTHROW(drogon::sync_wait(repository.update(kTripId, created.id, makeNewParticipant(), std::nullopt)));
}

DROGON_TEST(SqliteParticipantRepositoryUpdateRejectsEmailOfAnotherParticipantOfTheTrip) {
    auto repository = makeRepository();
    const auto ana = drogon::sync_wait(repository.create(kTripId, makeNewParticipant("ana@example.com")));
    (void)drogon::sync_wait(repository.create(kTripId, makeNewParticipant("luis@example.com")));

    CHECK_THROWS_AS(
        drogon::sync_wait(repository.update(kTripId, ana.id, makeNewParticipant("luis@example.com"), std::nullopt)),
        ConflictError);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, ana.id));
    REQUIRE(stored.has_value());
    CHECK(stored->email == "ana@example.com");
    CHECK(stored->version == 1);
}

DROGON_TEST(SqliteParticipantRepositoryUpdateReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.update(kTripId, "does-not-exist", makeChanges(), std::nullopt)).has_value());
    CHECK(!drogon::sync_wait(repository.update(kTripId, "does-not-exist", makeChanges(), 1)).has_value());
}

DROGON_TEST(SqliteParticipantRepositoryUpdateReturnsNulloptForParticipantOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));

    CHECK(!drogon::sync_wait(repository.update(kOtherTripId, created.id, makeChanges(), 1)).has_value());
}

DROGON_TEST(SqliteParticipantRepositoryUpdateWithStaleVersionThrows) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));
    (void)drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), 1)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.update(kTripId, created.id, makeNewParticipant(), 1)),
                    VersionConflictError);
}

// remove

DROGON_TEST(SqliteParticipantRepositoryRemoveDeletesParticipant) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));

    CHECK(drogon::sync_wait(repository.remove(kTripId, created.id, 1)));
    CHECK(!drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

DROGON_TEST(SqliteParticipantRepositoryRemoveReturnsFalseForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.remove(kTripId, "does-not-exist", std::nullopt)));
}

DROGON_TEST(SqliteParticipantRepositoryRemoveIgnoresParticipantOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));

    CHECK(!drogon::sync_wait(repository.remove(kOtherTripId, created.id, std::nullopt)));
    CHECK(drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

DROGON_TEST(SqliteParticipantRepositoryRemoveWithStaleVersionThrowsAndKeepsParticipant) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));
    (void)drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), std::nullopt)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.remove(kTripId, created.id, 1)), VersionConflictError);
    CHECK(drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

DROGON_TEST(SqliteParticipantRepositoryRemoveThrowsConflictForParticipantNamedByAnExpense) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));
    testDbClient()->execSqlSync(
        "INSERT INTO expenses (id, trip_id, paid_by_participant_id, description, amount_cents, currency_code, "
        "occurred_at, created_at, updated_at) VALUES ('expense-1', ?, ?, 'Dinner', 1000, 'COP', "
        "'2027-01-11T20:00:00Z', '2027-01-11T20:00:00Z', '2027-01-11T20:00:00Z')",
        std::string(kTripId), created.id);

    CHECK_THROWS_AS(drogon::sync_wait(repository.remove(kTripId, created.id, std::nullopt)), ConflictError);
    CHECK(drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

DROGON_TEST(SqliteParticipantRepositoryRemoveThrowsConflictForParticipantNamedByASettlement) {
    auto repository = makeRepository();
    const auto payer = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));
    insertParticipant("participant-receiver", kTripId);
    testDbClient()->execSqlSync(
        "INSERT INTO settlements (id, trip_id, from_participant_id, to_participant_id, amount_cents, currency_code, "
        "paid_at, created_at, updated_at) VALUES ('settlement-1', ?, ?, 'participant-receiver', 1000, 'COP', "
        "'2027-01-11T20:00:00Z', '2027-01-11T20:00:00Z', '2027-01-11T20:00:00Z')",
        std::string(kTripId), payer.id);

    CHECK_THROWS_AS(drogon::sync_wait(repository.remove(kTripId, payer.id, std::nullopt)), ConflictError);
    CHECK_THROWS_AS(drogon::sync_wait(repository.remove(kTripId, "participant-receiver", std::nullopt)), ConflictError);
    CHECK(drogon::sync_wait(repository.findById(kTripId, payer.id)).has_value());
}

// Deleting a trip

DROGON_TEST(SqliteParticipantRepositoryParticipantsAreDeletedWithTheirTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewParticipant()));

    testDbClient()->execSqlSync("DELETE FROM trips WHERE id = ?", std::string(kTripId));

    CHECK(!drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}
