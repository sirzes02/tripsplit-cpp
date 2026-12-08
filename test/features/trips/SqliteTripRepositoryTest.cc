#include "features/trips/data/repositories/SqliteTripRepository.h"

#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "support/TestDatabase.h"
#include "support/TripTestData.h"

// Integration tests: SqliteTripRepository and TripMapper against the real schema (see test_main.cc).

namespace {

using tripsplit::shared::Cursor;
using tripsplit::testsupport::clearTable;
using tripsplit::testsupport::kTestDbClientName;
using tripsplit::testsupport::testDbClient;
using tripsplit::trips::NewTrip;
using tripsplit::trips::SqliteTripRepository;
using tripsplit::trips::testdata::date;
using tripsplit::trips::testdata::makeNewTrip;

SqliteTripRepository makeRepository() {
    clearTable("trips");
    return SqliteTripRepository(kTestDbClientName);
}

// Inserts a row with a fixed created_at, to test ordering without depending on the clock.
void insertTrip(const std::string& tripId, const std::string& createdAt) {
    testDbClient()->execSqlSync("INSERT INTO trips (id, name, destination, start_date, end_date, created_at) "
                                "VALUES (?, 'Trip', 'Somewhere', '2027-01-10', '2027-01-15', ?)",
                                tripId, createdAt);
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

DROGON_TEST(SqliteTripRepositoryCreateStoresTripWithGeneratedIdAndCreatedAt) {
    auto repository = makeRepository();
    const auto before = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());

    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));

    CHECK(!created.id.empty());
    CHECK(created.createdAt >= before);

    const auto stored = drogon::sync_wait(repository.findById(created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->name == "Cartagena");
    CHECK(stored->destination == "Colombia");
    CHECK(stored->startDate == date(2027, 1, 10));
    CHECK(stored->endDate == date(2027, 1, 15));
    CHECK(stored->createdAt == created.createdAt);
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
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));

    const auto updated = drogon::sync_wait(repository.update(created.id, makeChanges()));

    REQUIRE(updated.has_value());
    CHECK(updated->id == created.id);
    CHECK(updated->createdAt == created.createdAt);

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

    CHECK(!drogon::sync_wait(repository.update("does-not-exist", makeChanges())).has_value());
}

// remove

DROGON_TEST(SqliteTripRepositoryRemoveDeletesTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewTrip()));

    CHECK(drogon::sync_wait(repository.remove(created.id)));
    CHECK(!drogon::sync_wait(repository.findById(created.id)).has_value());
}

DROGON_TEST(SqliteTripRepositoryRemoveReturnsFalseForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.remove("does-not-exist")));
}
