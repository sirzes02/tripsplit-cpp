#include "features/users/data/repositories/SqliteUserRepository.h"

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "shared/errors/ConflictError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/ids/UuidV7Generator.h"
#include "support/FixedClock.h"
#include "support/TestDatabase.h"
#include "support/UserTestData.h"

// Integration tests: SqliteUserRepository and UserMapper against the real schema (see test_main.cc).

namespace {

using tripsplit::shared::ConflictError;
using tripsplit::shared::UuidV7Generator;
using tripsplit::shared::VersionConflictError;
using tripsplit::testsupport::clearTable;
using tripsplit::testsupport::FixedClock;
using tripsplit::testsupport::kTestDbClientName;
using tripsplit::testsupport::testDbClient;
using tripsplit::users::NewUser;
using tripsplit::users::SqliteUserRepository;
using tripsplit::users::testdata::makeNewUser;

// 2027-01-01T09:30:00Z
const std::chrono::sys_seconds kNow =
    std::chrono::sys_days{std::chrono::year{2027} / 1 / 1} + std::chrono::hours{9} + std::chrono::minutes{30};

SqliteUserRepository makeRepository(std::shared_ptr<FixedClock> clock = std::make_shared<FixedClock>(kNow)) {
    clearTable("users");
    return SqliteUserRepository(std::move(clock), std::make_shared<UuidV7Generator>(), kTestDbClientName);
}

// Inserts a row with a fixed created_at, to test ordering without depending on the clock.
void insertUser(const std::string& userId, const std::string& createdAt) {
    testDbClient()->execSqlSync(
        "INSERT INTO users (id, name, email, created_at, updated_at) VALUES (?, 'User', ?, ?, ?)", userId,
        userId + "@example.com", createdAt, createdAt);
}

NewUser makeChanges() {
    return NewUser{.name = "Ana Gómez", .email = "ana.gomez@example.com"};
}

} // namespace

// create

DROGON_TEST(SqliteUserRepositoryCreateStoresUserWithGeneratedIdAndClockTime) {
    auto repository = makeRepository();

    const auto created = drogon::sync_wait(repository.create(makeNewUser()));

    CHECK(!created.id.empty());
    CHECK(created.createdAt == kNow);
    CHECK(created.updatedAt == kNow);
    CHECK(created.version == 1);

    const auto stored = drogon::sync_wait(repository.findById(created.id));
    REQUIRE(stored.has_value());
    CHECK(stored->name == "Ana");
    CHECK(stored->email == "ana@example.com");
    CHECK(stored->version == 1);
}

DROGON_TEST(SqliteUserRepositoryCreateRejectsTakenEmailIgnoringCase) {
    auto repository = makeRepository();
    (void)drogon::sync_wait(repository.create(makeNewUser("ana@example.com")));

    CHECK_THROWS_AS(drogon::sync_wait(repository.create(makeNewUser("ana@example.com"))), ConflictError);
    CHECK_THROWS_AS(drogon::sync_wait(repository.create(makeNewUser("ANA@Example.com"))), ConflictError);
}

// findPage

DROGON_TEST(SqliteUserRepositoryFindPageReturnsNewestFirstWithCursor) {
    auto repository = makeRepository();
    insertUser("user-1", "2026-01-01T10:00:00Z");
    insertUser("user-3", "2026-03-01T10:00:00Z");
    insertUser("user-2", "2026-02-01T10:00:00Z");

    const auto first = drogon::sync_wait(repository.findPage(2, std::nullopt));

    REQUIRE(first.items.size() == 2);
    CHECK(first.items[0].id == "user-3");
    CHECK(first.items[1].id == "user-2");
    REQUIRE(first.nextCursor.has_value());

    const auto second = drogon::sync_wait(repository.findPage(2, first.nextCursor));

    REQUIRE(second.items.size() == 1);
    CHECK(second.items[0].id == "user-1");
    CHECK(!second.nextCursor.has_value());
}

// findById

DROGON_TEST(SqliteUserRepositoryFindByIdReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.findById("does-not-exist")).has_value());
}

// update

DROGON_TEST(SqliteUserRepositoryUpdateReplacesFieldsAndBumpsVersion) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto repository = makeRepository(clock);
    const auto created = drogon::sync_wait(repository.create(makeNewUser()));
    clock->advance(std::chrono::minutes{5});

    const auto updated = drogon::sync_wait(repository.update(created.id, makeChanges(), 1));

    REQUIRE(updated.has_value());
    CHECK(updated->name == "Ana Gómez");
    CHECK(updated->email == "ana.gomez@example.com");
    CHECK(updated->createdAt == created.createdAt);
    CHECK(updated->updatedAt == kNow + std::chrono::minutes{5});
    CHECK(updated->version == 2);
}

DROGON_TEST(SqliteUserRepositoryUpdateKeepsOwnEmail) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewUser()));

    CHECK_NOTHROW(drogon::sync_wait(repository.update(created.id, makeNewUser(), std::nullopt)));
}

DROGON_TEST(SqliteUserRepositoryUpdateRejectsEmailOfAnotherUser) {
    auto repository = makeRepository();
    const auto ana = drogon::sync_wait(repository.create(makeNewUser("ana@example.com")));
    (void)drogon::sync_wait(repository.create(makeNewUser("luis@example.com")));

    CHECK_THROWS_AS(drogon::sync_wait(repository.update(ana.id, makeNewUser("luis@example.com"), std::nullopt)),
                    ConflictError);

    const auto stored = drogon::sync_wait(repository.findById(ana.id));
    REQUIRE(stored.has_value());
    CHECK(stored->email == "ana@example.com");
    CHECK(stored->version == 1);
}

DROGON_TEST(SqliteUserRepositoryUpdateReturnsNulloptForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.update("does-not-exist", makeChanges(), std::nullopt)).has_value());
    CHECK(!drogon::sync_wait(repository.update("does-not-exist", makeChanges(), 1)).has_value());
}

DROGON_TEST(SqliteUserRepositoryUpdateWithStaleVersionThrows) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewUser()));
    (void)drogon::sync_wait(repository.update(created.id, makeChanges(), 1)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.update(created.id, makeNewUser(), 1)), VersionConflictError);
}

// remove

DROGON_TEST(SqliteUserRepositoryRemoveDeletesUser) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewUser()));

    CHECK(drogon::sync_wait(repository.remove(created.id, 1)));
    CHECK(!drogon::sync_wait(repository.findById(created.id)).has_value());
}

DROGON_TEST(SqliteUserRepositoryRemoveReturnsFalseForUnknownId) {
    auto repository = makeRepository();

    CHECK(!drogon::sync_wait(repository.remove("does-not-exist", std::nullopt)));
}

DROGON_TEST(SqliteUserRepositoryRemoveWithStaleVersionThrowsAndKeepsUser) {
    auto repository = makeRepository();
    const auto created = drogon::sync_wait(repository.create(makeNewUser()));
    (void)drogon::sync_wait(repository.update(created.id, makeChanges(), std::nullopt)); // now at version 2

    CHECK_THROWS_AS(drogon::sync_wait(repository.remove(created.id, 1)), VersionConflictError);
    CHECK(drogon::sync_wait(repository.findById(created.id)).has_value());
}
