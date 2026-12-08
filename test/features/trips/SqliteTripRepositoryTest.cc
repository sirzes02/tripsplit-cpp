#include "features/trips/data/repositories/SqliteTripRepository.h"

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "shared/errors/VersionConflictError.h"
#include "shared/ids/UuidV7Generator.h"
#include "support/FixedClock.h"
#include "support/TestDatabase.h"
#include "support/TripTestData.h"

// Integration tests: SqliteTripRepository and TripMapper against the real schema (see test_main.cc).

namespace {

using tripsplit::shared::Cursor;
using tripsplit::shared::UuidV7Generator;
using tripsplit::shared::VersionConflictError;
using tripsplit::testsupport::clearTable;
using tripsplit::testsupport::FixedClock;
using tripsplit::testsupport::kTestDbClientName;
using tripsplit::testsupport::testDbClient;
using tripsplit::trips::NewTrip;
using tripsplit::trips::SqliteTripRepository;
using tripsplit::trips::testdata::date;
using tripsplit::trips::testdata::makeNewTrip;

// 2027-01-01T09:30:00Z
const std::chrono::sys_seconds kNow =
    std::chrono::sys_days{std::chrono::year{2027} / 1 / 1} + std::chrono::hours{9} + std::chrono::minutes{30};

SqliteTripRepository makeRepository(std::shared_ptr<FixedClock> clock = std::make_shared<FixedClock>(kNow)) {
    clearTable("trips");
    return SqliteTripRepository(std::move(clock), std::make_shared<UuidV7Generator>(), kTestDbClientName);
}

// Inserts a row with a fixed created_at, to test ordering without depending on the clock.
void insertTrip(const std::string& tripId, const std::string& createdAt) {
    testDbClient()->execSqlSync(
        "INSERT INTO trips (id, name, destination, start_date, end_date, created_at, updated_at) "
        "VALUES (?, 'Trip', 'Somewhere', '2027-01-10', '2027-01-15', ?, ?)",
        tripId, createdAt, createdAt);
}

NewTrip makeChanges() {
    return NewTrip{
        .name = "Coffee route",
        .destination = "Salento",
        .startDate = date(2027, 3, 1),
        .endDate = date(2027, 3, 4),
    };
}

} // namespace

// create

DROGON_TEST(SqliteTripRepositoryCreateStoresTripWithGeneratedIdAndClockTime) {
    auto repository = makeRepository();

    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));

    CHECK(!created.id.empty());
    CHECK(created.createdAt == kNow);
    CHECK(created.updatedAt == kNow);
    CHECK(created.version == 1);

    const auto stored = drogon::sync_wait(repository.findById(created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->name == "Cartagena");
    CHECK(stored->destination == "Colombia");
    CHECK(stored->startDate == date(2027, 1, 10));
    CHECK(stored->endDate == date(2027, 1, 15));
    CHECK(stored->createdAt == created.createdAt);
    CHECK(stored->updatedAt == kNow);
    CHECK(stored->version == 1);
}

DROGON_TEST(SqliteTripRepositoryCreateGeneratesDifferentIds) {
    auto repository = makeRepository();

    const auto first = drogon::sync_wait(repository.create(makeNewTrip()));
    const auto second = drogon::sync_wait(repository.create(makeNewTrip()));

    CHECK(first.id != second.id);
}

// findPage

DROGON_TEST(SqliteTripRepositoryFindPageReturnsNewestFirst) {
    auto repository = makeRepository();
    insertTrip("trip-old", "2026-01-01T10:00:00Z");
    insertTrip("trip-new", "2026-03-01T10:00:00Z");
    insertTrip("trip-mid", "2026-02-01T10:00:00Z");

    const auto page = drogon::sync_wait(repository.findPage(10, std::nullopt));

    REQUIRE(page.items.size() == 3);
    CHECK(page.items[0].id == "trip-new");
    CHECK(page.items[1].id == "trip-mid");
    CHECK(page.items[2].id == "trip-old");
    CHECK(!page.nextCursor.has_value());
}

DROGON_TEST(SqliteTripRepositoryFindPageBreaksTiesById) {
    auto repository = makeRepository();
    insertTrip("trip-a", "2026-01-01T10:00:00Z");
    insertTrip("trip-c", "2026-01-01T10:00:00Z");
    insertTrip("trip-b", "2026-01-01T10:00:00Z");

    const auto page = drogon::sync_wait(repository.findPage(10, std::nullopt));

    REQUIRE(page.items.size() == 3);
    CHECK(page.items[0].id == "trip-c");
    CHECK(page.items[1].id == "trip-b");
    CHECK(page.items[2].id == "trip-a");
}

DROGON_TEST(SqliteTripRepositoryFindPageKeepsCreationOrderWithinTheSameSecond) {
    auto repository = makeRepository(); // the clock does not move: the three trips share createdAt
    const auto first = drogon::sync_wait(repository.create(makeNewTrip()));
    const auto second = drogon::sync_wait(repository.create(makeNewTrip()));
    const auto third = drogon::sync_wait(repository.create(makeNewTrip()));

    const auto page = drogon::sync_wait(repository.findPage(10, std::nullopt));

    REQUIRE(page.items.size() == 3);
    CHECK(page.items[0].id == third.id);
    CHECK(page.items[1].id == second.id);
    CHECK(page.items[2].id == first.id);
}

DROGON_TEST(SqliteTripRepositoryFindPageStopsAtLimitAndReturnsCursor) {
    auto repository = makeRepository();
    insertTrip("trip-1", "2026-01-01T10:00:00Z");
    insertTrip("trip-2", "2026-02-01T10:00:00Z");
    insertTrip("trip-3", "2026-03-01T10:00:00Z");

    const auto page = drogon::sync_wait(repository.findPage(2, std::nullopt));

    REQUIRE(page.items.size() == 2);
    CHECK(page.items[0].id == "trip-3");
    CHECK(page.items[1].id == "trip-2");
    REQUIRE(page.nextCursor.has_value());
    CHECK(page.nextCursor->id == "trip-2");
}

DROGON_TEST(SqliteTripRepositoryFindPageWalksAllPagesWithoutGapsOrRepeats) {
    auto repository = makeRepository();
    // Two trips share a second and fall on different pages: the cursor must split them correctly
    insertTrip("trip-1", "2026-01-01T10:00:00Z");
    insertTrip("trip-2", "2026-02-01T10:00:00Z");
    insertTrip("trip-3", "2026-02-01T10:00:00Z");
    insertTrip("trip-4", "2026-03-01T10:00:00Z");
    insertTrip("trip-5", "2026-04-01T10:00:00Z");

    std::vector<std::string> seen;
    std::optional<Cursor> cursor;
    int pages = 0;

    do {
        const auto page = drogon::sync_wait(repository.findPage(2, cursor));

        for (const auto& trip : page.items) {
            seen.push_back(trip.id);
        }

        cursor = page.nextCursor;
        ++pages;
    } while (cursor && pages < 10);

    const std::vector<std::string> expected{"trip-5", "trip-4", "trip-3", "trip-2", "trip-1"};
    CHECK(seen == expected);
    CHECK(pages == 3);
}

DROGON_TEST(SqliteTripRepositoryFindPageReturnsEmptyPageWithoutTrips) {
    auto repository = makeRepository();

    const auto page = drogon::sync_wait(repository.findPage(10, std::nullopt));

    CHECK(page.items.empty());
    CHECK(!page.nextCursor.has_value());
}

// findById

DROGON_TEST(SqliteTripRepositoryFindByIdReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.findById("does-not-exist")).has_value());
}

// update

DROGON_TEST(SqliteTripRepositoryUpdateReplacesFieldsAndKeepsIdAndCreatedAt) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto repository = makeRepository(clock);
    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));
    clock->advance(std::chrono::minutes{5});

    const auto updated = drogon::sync_wait(repository.update(created.id, makeChanges(), std::nullopt));

    REQUIRE(updated.has_value());
    CHECK(updated->id == created.id);
    CHECK(updated->createdAt == created.createdAt);
    CHECK(updated->updatedAt == kNow + std::chrono::minutes{5});
    CHECK(updated->version == 2);

    const auto stored = drogon::sync_wait(repository.findById(created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->name == "Coffee route");
    CHECK(stored->destination == "Salento");
    CHECK(stored->startDate == date(2027, 3, 1));
    CHECK(stored->endDate == date(2027, 3, 4));
    CHECK(stored->createdAt == created.createdAt);
}

DROGON_TEST(SqliteTripRepositoryUpdateReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.update("does-not-exist", makeChanges(), std::nullopt)).has_value());
    CHECK(!drogon::sync_wait(repository.update("does-not-exist", makeChanges(), 1)).has_value());
}

DROGON_TEST(SqliteTripRepositoryUpdateWithCurrentVersionSucceeds) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));

    const auto updated = drogon::sync_wait(repository.update(created.id, makeChanges(), 1));

    REQUIRE(updated.has_value());
    CHECK(updated->version == 2);
}

DROGON_TEST(SqliteTripRepositoryUpdateWithStaleVersionThrowsAndKeepsTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));
    (void)drogon::sync_wait(repository.update(created.id, makeChanges(), 1)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.update(created.id, makeNewTrip(), 1)), VersionConflictError);

    const auto stored = drogon::sync_wait(repository.findById(created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->name == "Coffee route");
    CHECK(stored->version == 2);
}

// remove

DROGON_TEST(SqliteTripRepositoryRemoveDeletesTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));

    CHECK(drogon::sync_wait(repository.remove(created.id, std::nullopt)));
    CHECK(!drogon::sync_wait(repository.findById(created.id)).has_value());
}

DROGON_TEST(SqliteTripRepositoryRemoveReturnsFalseForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.remove("does-not-exist", std::nullopt)));
    CHECK(!drogon::sync_wait(repository.remove("does-not-exist", 1)));
}

DROGON_TEST(SqliteTripRepositoryRemoveWithCurrentVersionDeletesTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));

    CHECK(drogon::sync_wait(repository.remove(created.id, 1)));
    CHECK(!drogon::sync_wait(repository.findById(created.id)).has_value());
}

DROGON_TEST(SqliteTripRepositoryRemoveWithStaleVersionThrowsAndKeepsTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));
    (void)drogon::sync_wait(repository.update(created.id, makeChanges(), std::nullopt)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.remove(created.id, 1)), VersionConflictError);
    CHECK(drogon::sync_wait(repository.findById(created.id)).has_value());
}
