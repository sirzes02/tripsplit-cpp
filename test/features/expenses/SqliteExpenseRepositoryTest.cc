#include "features/expenses/data/repositories/SqliteExpenseRepository.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "features/expenses/domain/models/NewExpense.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/ids/UuidV7Generator.h"
#include "support/ExpenseTestData.h"
#include "support/FixedClock.h"
#include "support/TestDatabase.h"

// Integration tests: SqliteExpenseRepository and ExpenseMapper against the real schema (see test_main.cc).

namespace {

using tripsplit::expenses::NewExpense;
using tripsplit::expenses::SqliteExpenseRepository;
using tripsplit::expenses::testdata::kAnaId;
using tripsplit::expenses::testdata::kLuisId;
using tripsplit::expenses::testdata::kOccurredAt;
using tripsplit::expenses::testdata::kTripId;
using tripsplit::expenses::testdata::makeNewExpense;
using tripsplit::expenses::testdata::makeShare;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::UuidV7Generator;
using tripsplit::shared::ValidationError;
using tripsplit::shared::VersionConflictError;
using tripsplit::testsupport::clearTable;
using tripsplit::testsupport::FixedClock;
using tripsplit::testsupport::kTestDbClientName;
using tripsplit::testsupport::testDbClient;

constexpr auto kOtherTripId = "trip-2";
constexpr auto kOtherTripParticipantId = "participant-of-trip-2";

// 2027-01-01T09:30:00Z
const std::chrono::sys_seconds kNow =
    std::chrono::sys_days{std::chrono::year{2027} / 1 / 1} + std::chrono::hours{9} + std::chrono::minutes{30};

void insertTrip(const std::string& tripId) {
    testDbClient()->execSqlSync("INSERT INTO trips (id, name, destination, start_date, end_date, created_at, "
                                "updated_at) VALUES (?, 'Trip', 'Somewhere', '2027-01-10', '2027-01-15', "
                                "'2026-01-01T10:00:00Z', '2026-01-01T10:00:00Z')",
                                tripId);
}

void insertParticipant(const std::string& participantId, const std::string& tripId) {
    testDbClient()->execSqlSync("INSERT INTO participants (id, trip_id, name, created_at, updated_at) "
                                "VALUES (?, ?, 'Participant', '2026-01-01T10:00:00Z', '2026-01-01T10:00:00Z')",
                                participantId, tripId);
}

// Starts each test with two trips: trip-1 with Ana and Luis, trip-2 with a participant of its own. Deleting the trips
// deletes their participants, expenses and shares too (ON DELETE CASCADE).
SqliteExpenseRepository makeRepository(std::shared_ptr<FixedClock> clock = std::make_shared<FixedClock>(kNow)) {
    clearTable("trips");
    insertTrip(kTripId);
    insertTrip(kOtherTripId);
    insertParticipant(kAnaId, kTripId);
    insertParticipant(kLuisId, kTripId);
    insertParticipant(kOtherTripParticipantId, kOtherTripId);
    return SqliteExpenseRepository(std::move(clock), std::make_shared<UuidV7Generator>(), kTestDbClientName);
}

std::int64_t countExpenses() {
    return testDbClient()->execSqlSync("SELECT COUNT(*) AS found FROM expenses")[0]["found"].as<std::int64_t>();
}

std::int64_t countSharesOf(const std::string& expenseId) {
    return testDbClient()
        ->execSqlSync("SELECT COUNT(*) AS found FROM expense_shares WHERE expense_id = ?", expenseId)[0]["found"]
        .as<std::int64_t>();
}

// Luis paid 30.00 USD alone
NewExpense makeChanges() {
    return NewExpense{.description = "Taxi",
                      .amountCents = 3000,
                      .currencyCode = "USD",
                      .paidByParticipantId = kLuisId,
                      .occurredAt = kOccurredAt + std::chrono::hours{1},
                      .shares = {makeShare(kLuisId, 10000, 3000)}};
}

} // namespace

// create

DROGON_TEST(SqliteExpenseRepositoryCreateStoresExpenseWithSharesInOrder) {
    auto repository = makeRepository();

    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));

    CHECK(!created.id.empty());
    CHECK(created.tripId == kTripId);
    CHECK(created.createdAt == kNow);
    CHECK(created.updatedAt == kNow);
    CHECK(created.version == 1);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->description == "Dinner");
    CHECK(stored->amountCents == 1001);
    CHECK(stored->currencyCode == "COP");
    CHECK(stored->paidByParticipantId == kAnaId);
    CHECK(stored->occurredAt == kOccurredAt);
    REQUIRE(stored->shares.size() == 2);
    CHECK(stored->shares[0].participantId == kAnaId);
    CHECK(stored->shares[0].shareBasisPoints == 5000);
    CHECK(stored->shares[0].amountOwedCents == 501);
    CHECK(stored->shares[1].participantId == kLuisId);
    CHECK(stored->shares[1].amountOwedCents == 500);
}

DROGON_TEST(SqliteExpenseRepositoryCreateThrowsNotFoundForUnknownTrip) {
    auto repository = makeRepository();

    CHECK_THROWS_AS(drogon::sync_wait(repository.create("missing-trip", makeNewExpense())), NotFoundError);
    CHECK(countExpenses() == 0);
}

DROGON_TEST(SqliteExpenseRepositoryCreateRejectsPayerOfAnotherTrip) {
    auto repository = makeRepository();
    auto newExpense = makeNewExpense();
    newExpense.paidByParticipantId = kOtherTripParticipantId;

    CHECK_THROWS_AS(drogon::sync_wait(repository.create(kTripId, newExpense)), ValidationError);
    CHECK(countExpenses() == 0);
}

DROGON_TEST(SqliteExpenseRepositoryCreateRejectsUnknownParticipantInShares) {
    auto repository = makeRepository();
    auto newExpense = makeNewExpense();
    newExpense.shares[1].participantId = "does-not-exist";

    CHECK_THROWS_AS(drogon::sync_wait(repository.create(kTripId, newExpense)), ValidationError);
    CHECK(countExpenses() == 0);
}

// tripExists

DROGON_TEST(SqliteExpenseRepositoryTripExists) {
    auto repository = makeRepository();

    CHECK(drogon::sync_wait(repository.tripExists(kTripId)));
    CHECK(!drogon::sync_wait(repository.tripExists("missing-trip")));
}

// findPage

DROGON_TEST(SqliteExpenseRepositoryFindPageReturnsNewestFirstWithTheirShares) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto repository = makeRepository(clock);
    const auto first = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));
    clock->advance(std::chrono::minutes{1});
    const auto second = drogon::sync_wait(repository.create(kTripId, makeChanges()));
    clock->advance(std::chrono::minutes{1});
    const auto third = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));

    const auto firstPage = drogon::sync_wait(repository.findPage(kTripId, 2, std::nullopt));

    REQUIRE(firstPage.items.size() == 2);
    CHECK(firstPage.items[0].id == third.id);
    CHECK(firstPage.items[0].shares.size() == 2);
    CHECK(firstPage.items[1].id == second.id);
    REQUIRE(firstPage.items[1].shares.size() == 1);
    CHECK(firstPage.items[1].shares[0].participantId == kLuisId);
    REQUIRE(firstPage.nextCursor.has_value());

    const auto secondPage = drogon::sync_wait(repository.findPage(kTripId, 2, firstPage.nextCursor));

    REQUIRE(secondPage.items.size() == 1);
    CHECK(secondPage.items[0].id == first.id);
    CHECK(secondPage.items[0].shares.size() == 2);
    CHECK(!secondPage.nextCursor.has_value());
}

DROGON_TEST(SqliteExpenseRepositoryFindPageOnlyReturnsExpensesOfTheTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));
    auto otherTripExpense = makeChanges();
    otherTripExpense.paidByParticipantId = kOtherTripParticipantId;
    otherTripExpense.shares = {makeShare(kOtherTripParticipantId, 10000, 3000)};
    (void)drogon::sync_wait(repository.create(kOtherTripId, otherTripExpense));

    const auto page = drogon::sync_wait(repository.findPage(kTripId, 10, std::nullopt));

    REQUIRE(page.items.size() == 1);
    CHECK(page.items[0].id == created.id);
}

DROGON_TEST(SqliteExpenseRepositoryFindPageOfTripWithoutExpensesIsEmpty) {
    auto repository = makeRepository();

    const auto page = drogon::sync_wait(repository.findPage(kTripId, 10, std::nullopt));

    CHECK(page.items.empty());
    CHECK(!page.nextCursor.has_value());
}

// findById

DROGON_TEST(SqliteExpenseRepositoryFindByIdReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.findById(kTripId, "does-not-exist")).has_value());
}

DROGON_TEST(SqliteExpenseRepositoryFindByIdReturnsNulloptForExpenseOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));

    CHECK(!drogon::sync_wait(repository.findById(kOtherTripId, created.id)).has_value());
}

// update

DROGON_TEST(SqliteExpenseRepositoryUpdateReplacesFieldsAndSharesAndBumpsVersion) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto repository = makeRepository(clock);
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));
    clock->advance(std::chrono::minutes{5});

    const auto updated = drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), 1));

    REQUIRE(updated.has_value());
    CHECK(updated->description == "Taxi");
    CHECK(updated->amountCents == 3000);
    CHECK(updated->currencyCode == "USD");
    CHECK(updated->paidByParticipantId == kLuisId);
    CHECK(updated->occurredAt == kOccurredAt + std::chrono::hours{1});
    CHECK(updated->createdAt == created.createdAt);
    CHECK(updated->updatedAt == kNow + std::chrono::minutes{5});
    CHECK(updated->version == 2);
    REQUIRE(updated->shares.size() == 1);
    CHECK(updated->shares[0].amountOwedCents == 3000);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    REQUIRE(stored->shares.size() == 1);
    CHECK(stored->shares[0].participantId == kLuisId);
    CHECK(countSharesOf(created.id) == 1);
}

DROGON_TEST(SqliteExpenseRepositoryUpdateReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.update(kTripId, "does-not-exist", makeChanges(), std::nullopt)).has_value());
    CHECK(!drogon::sync_wait(repository.update(kTripId, "does-not-exist", makeChanges(), 1)).has_value());
}

DROGON_TEST(SqliteExpenseRepositoryUpdateReturnsNulloptForExpenseOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));

    CHECK(!drogon::sync_wait(repository.update(kOtherTripId, created.id, makeChanges(), 1)).has_value());
}

DROGON_TEST(SqliteExpenseRepositoryUpdateWithStaleVersionThrowsAndKeepsShares) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));
    (void)drogon::sync_wait(repository.update(kTripId, created.id, makeNewExpense(), 1)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), 1)), VersionConflictError);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->description == "Dinner");
    CHECK(stored->version == 2);
    CHECK(countSharesOf(created.id) == 2);
}

DROGON_TEST(SqliteExpenseRepositoryUpdateRejectsParticipantOfAnotherTripAndKeepsExpense) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));
    auto changes = makeChanges();
    changes.shares = {makeShare(kOtherTripParticipantId, 10000, 3000)};

    CHECK_THROWS_AS(drogon::sync_wait(repository.update(kTripId, created.id, changes, std::nullopt)), ValidationError);

    const auto stored = drogon::sync_wait(repository.findById(kTripId, created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->version == 1);
    CHECK(stored->shares.size() == 2);
}

// remove

DROGON_TEST(SqliteExpenseRepositoryRemoveDeletesExpenseAndItsShares) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));

    CHECK(drogon::sync_wait(repository.remove(kTripId, created.id, 1)));
    CHECK(!drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
    CHECK(countSharesOf(created.id) == 0);
}

DROGON_TEST(SqliteExpenseRepositoryRemoveReturnsFalseForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.remove(kTripId, "does-not-exist", std::nullopt)));
    CHECK(!drogon::sync_wait(repository.remove(kTripId, "does-not-exist", 1)));
}

DROGON_TEST(SqliteExpenseRepositoryRemoveIgnoresExpenseOfAnotherTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));

    CHECK(!drogon::sync_wait(repository.remove(kOtherTripId, created.id, std::nullopt)));
    CHECK(drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

DROGON_TEST(SqliteExpenseRepositoryRemoveWithStaleVersionThrowsAndKeepsExpense) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));
    (void)drogon::sync_wait(repository.update(kTripId, created.id, makeChanges(), std::nullopt)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.remove(kTripId, created.id, 1)), VersionConflictError);
    CHECK(drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
}

// Deleting a trip

DROGON_TEST(SqliteExpenseRepositoryExpensesAreDeletedWithTheirTrip) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(kTripId, makeNewExpense()));

    // Its participants are named by the expense, yet the trip can be deleted: the cascade removes the expense first
    testDbClient()->execSqlSync("DELETE FROM trips WHERE id = ?", std::string(kTripId));

    CHECK(!drogon::sync_wait(repository.findById(kTripId, created.id)).has_value());
    CHECK(countSharesOf(created.id) == 0);
}
