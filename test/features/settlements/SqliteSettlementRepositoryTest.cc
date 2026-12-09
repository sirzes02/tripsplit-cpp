#include "features/settlements/data/repositories/SqliteSettlementRepository.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "features/settlements/domain/models/NewSettlement.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/ids/UuidV7Generator.h"
#include "support/FixedClock.h"
#include "support/SettlementTestData.h"
#include "support/TestDatabase.h"

// Integration tests: SqliteSettlementRepository and SettlementMapper against the real schema (see test_main.cc).

namespace {

using tripsplit::settlements::NewSettlement;
using tripsplit::settlements::SqliteSettlementRepository;
using tripsplit::settlements::testdata::kAnaId;
using tripsplit::settlements::testdata::kLuisId;
using tripsplit::settlements::testdata::kPaidAt;
using tripsplit::settlements::testdata::kTripId;
using tripsplit::settlements::testdata::makeNewSettlement;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::UuidV7Generator;
using tripsplit::shared::ValidationError;
using tripsplit::shared::VersionConflictError;
using tripsplit::testsupport::clearTable;
using tripsplit::testsupport::FixedClock;
using tripsplit::testsupport::insertParticipant;
using tripsplit::testsupport::insertTrip;
using tripsplit::testsupport::kNow;
using tripsplit::testsupport::kTestDbClientName;
using tripsplit::testsupport::testDbClient;

constexpr auto kOtherTripId = "trip-2";
constexpr auto kOtherTripParticipantId = "participant-of-trip-2";
constexpr auto kOtherTripSecondParticipantId = "participant-of-trip-2-b";

// Starts each test with two trips: trip-1 with Ana and Luis, trip-2 with two participants of its own. Deleting the
// trips deletes their participants and settlements too (ON DELETE CASCADE).
SqliteSettlementRepository makeRepository(std::shared_ptr<FixedClock> clock = std::make_shared<FixedClock>(kNow)) {
    clearTable("trips");
    insertTrip(kTripId);
    insertTrip(kOtherTripId);
    insertParticipant(kAnaId, kTripId);
    insertParticipant(kLuisId, kTripId);
    insertParticipant(kOtherTripParticipantId, kOtherTripId);
    insertParticipant(kOtherTripSecondParticipantId, kOtherTripId);
    return SqliteSettlementRepository(std::move(clock), std::make_shared<UuidV7Generator>(), kTestDbClientName);
}

std::int64_t countSettlements() {
    return testDbClient()->execSqlSync("SELECT COUNT(*) AS found FROM settlements")[0]["found"].as<std::int64_t>();
}

// Ana paid Luis 30.00 USD an hour later, with no note
NewSettlement makeChanges() {
    return NewSettlement{.fromParticipantId = kAnaId,
                         .toParticipantId = kLuisId,
                         .amountCents = 3000,
                         .currencyCode = "USD",
                         .paidAt = kPaidAt + std::chrono::hours{1},
                         .note = std::nullopt};
}

} // namespace

// create

DROGON_TEST(SqliteSettlementRepositoryCreateStoresSettlement) {
    auto repository = makeRepository();

    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));

    CHECK(!created.id.empty());
    CHECK(created.tripId == kTripId);
    CHECK(created.createdAt == kNow);
    CHECK(created.updatedAt == kNow);
    CHECK(created.version == 1);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->fromParticipantId == kLuisId);
    CHECK(stored->toParticipantId == kAnaId);
    CHECK(stored->amountCents == 5000);
    CHECK(stored->currencyCode == "COP");
    CHECK(stored->paidAt == kPaidAt);
    CHECK(stored->note == "Dinner");
    CHECK(stored->createdAt == kNow);
    CHECK(stored->version == 1);
}

DROGON_TEST(SqliteSettlementRepositoryCreateStoresMissingNoteAsNull) {
    auto repository = makeRepository();
    auto newSettlement = makeNewSettlement();
    newSettlement.note.reset();

    const auto created = drogon::sync_wait(repository.create(kTripId, newSettlement));

    const auto row = testDbClient()->execSqlSync("SELECT note FROM settlements WHERE id = ?", created.id);
    REQUIRE(row.size() == 1);
    CHECK(row[0]["note"].isNull());
    CHECK(!drogon::sync_wait(repository.findById(kTripId, created.id))->note.has_value());
}

DROGON_TEST(SqliteSettlementRepositoryCreateThrowsNotFoundForUnknownTrip) {
    auto repository = makeRepository();

    CHECK_THROWS_AS(drogon::sync_wait(repository.create("missing-trip", makeNewSettlement())), NotFoundError);
    CHECK(countSettlements() == 0);
}

DROGON_TEST(SqliteSettlementRepositoryCreateRejectsParticipantOfAnotherTrip) {
    auto repository = makeRepository();
    auto fromOtherTrip = makeNewSettlement();
    fromOtherTrip.fromParticipantId = kOtherTripParticipantId;
    auto toUnknown = makeNewSettlement();
    toUnknown.toParticipantId = "does-not-exist";

    CHECK_THROWS_AS(drogon::sync_wait(repository.create(kTripId, fromOtherTrip)), ValidationError);
    CHECK_THROWS_AS(drogon::sync_wait(repository.create(kTripId, toUnknown)), ValidationError);
    CHECK(countSettlements() == 0);
}

// tripExists

DROGON_TEST(SqliteSettlementRepositoryTripExists) {
    auto repository = makeRepository();

    CHECK(drogon::sync_wait(repository.tripExists(kTripId)));
    CHECK(!drogon::sync_wait(repository.tripExists("missing-trip")));
}

// findPage

DROGON_TEST(SqliteSettlementRepositoryFindPageReturnsNewestFirstWithCursor) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto repository = makeRepository(clock);
    const auto first = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));
    clock->advance(std::chrono::minutes{1});
    const auto second = drogon::sync_wait(repository.create(kTripId, makeChanges()));
    clock->advance(std::chrono::minutes{1});
    const auto third = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));

    const auto firstPage = drogon::sync_wait(repository.findPage(kTripId, 2, std::nullopt));

    REQUIRE(firstPage.items.size() == 2);
    CHECK(firstPage.items[0].id == third.id);
    CHECK(firstPage.items[1].id == second.id);
    CHECK(!firstPage.items[1].note.has_value());
    REQUIRE(firstPage.nextCursor.has_value());

    const auto secondPage = drogon::sync_wait(repository.findPage(kTripId, 2, firstPage.nextCursor));

    REQUIRE(secondPage.items.size() == 1);
    CHECK(secondPage.items[0].id == first.id);
    CHECK(!secondPage.nextCursor.has_value());
}

DROGON_TEST(SqliteSettlementRepositoryFindPageOnlyReturnsSettlementsOfTheTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));
    auto otherTripSettlement = makeChanges();
    otherTripSettlement.fromParticipantId = kOtherTripParticipantId;
    otherTripSettlement.toParticipantId = kOtherTripSecondParticipantId;
    (void)drogon::sync_wait(repository.create(kOtherTripId, otherTripSettlement));

    const auto page = drogon::sync_wait(repository.findPage(kTripId, 10, std::nullopt));

    REQUIRE(page.items.size() == 1);
    CHECK(page.items[0].id == created.id);
}

DROGON_TEST(SqliteSettlementRepositoryFindPageOfTripWithoutSettlementsIsEmpty) {
    auto repository = makeRepository();

    const auto page = drogon::sync_wait(repository.findPage(kTripId, 10, std::nullopt));

    CHECK(page.items.empty());
    CHECK(!page.nextCursor.has_value());
}

// findById

DROGON_TEST(SqliteSettlementRepositoryFindByIdReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.findById(kTripId, "does-not-exist")).has_value());
}

DROGON_TEST(SqliteSettlementRepositoryFindByIdReturnsNulloptForSettlementOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));

    CHECK(!drogon::sync_wait(repository.findById(kOtherTripId, created.id)).has_value());
}

// update

DROGON_TEST(SqliteSettlementRepositoryUpdateReplacesFieldsAndBumpsVersion) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto repository = makeRepository(clock);
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));
    clock->advance(std::chrono::minutes{5});

    const auto updated = drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), 1));

    REQUIRE(updated.has_value());
    CHECK(updated->fromParticipantId == kAnaId);
    CHECK(updated->toParticipantId == kLuisId);
    CHECK(updated->amountCents == 3000);
    CHECK(updated->currencyCode == "USD");
    CHECK(updated->paidAt == kPaidAt + std::chrono::hours{1});
    CHECK(!updated->note.has_value());
    CHECK(updated->createdAt == created.createdAt);
    CHECK(updated->updatedAt == kNow + std::chrono::minutes{5});
    CHECK(updated->version == 2);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->amountCents == 3000);
    CHECK(!stored->note.has_value());
    CHECK(stored->version == 2);
}

DROGON_TEST(SqliteSettlementRepositoryUpdateReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.update(kTripId, "does-not-exist", makeChanges(), std::nullopt)).has_value());
    CHECK(!drogon::sync_wait(repository.update(kTripId, "does-not-exist", makeChanges(), 1)).has_value());
}

DROGON_TEST(SqliteSettlementRepositoryUpdateReturnsNulloptForSettlementOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));

    CHECK(!drogon::sync_wait(repository.update(kOtherTripId, created.id, makeChanges(), 1)).has_value());
}

DROGON_TEST(SqliteSettlementRepositoryUpdateWithStaleVersionThrowsAndKeepsSettlement) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));
    (void)drogon::sync_wait(repository.update(kTripId, created.id, makeNewSettlement(), 1)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), 1)), VersionConflictError);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->amountCents == 5000);
    CHECK(stored->version == 2);
}

DROGON_TEST(SqliteSettlementRepositoryUpdateRejectsParticipantOfAnotherTripAndKeepsSettlement) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));
    auto changes = makeChanges();
    changes.toParticipantId = kOtherTripParticipantId;

    CHECK_THROWS_AS(drogon::sync_wait(repository.update(kTripId, created.id, changes, std::nullopt)), ValidationError);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->toParticipantId == kAnaId);
    CHECK(stored->version == 1);
}

// remove

DROGON_TEST(SqliteSettlementRepositoryRemoveDeletesSettlement) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));

    CHECK(drogon::sync_wait(repository.remove(kTripId, created.id, 1)));
    CHECK(!drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

DROGON_TEST(SqliteSettlementRepositoryRemoveReturnsFalseForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.remove(kTripId, "does-not-exist", std::nullopt)));
    CHECK(!drogon::sync_wait(repository.remove(kTripId, "does-not-exist", 1)));
}

DROGON_TEST(SqliteSettlementRepositoryRemoveIgnoresSettlementOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));

    CHECK(!drogon::sync_wait(repository.remove(kOtherTripId, created.id, std::nullopt)));
    CHECK(drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

DROGON_TEST(SqliteSettlementRepositoryRemoveWithStaleVersionThrowsAndKeepsSettlement) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));
    (void)drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), std::nullopt)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.remove(kTripId, created.id, 1)), VersionConflictError);
    CHECK(drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

// Deleting a trip

DROGON_TEST(SqliteSettlementRepositorySettlementsAreDeletedWithTheirTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewSettlement()));

    // Its participants are named by the settlement, yet the trip can be deleted: the cascade removes it first
    testDbClient()->execSqlSync("DELETE FROM trips WHERE id = ?", std::string(kTripId));

    CHECK(!drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
    CHECK(countSettlements() == 0);
}
