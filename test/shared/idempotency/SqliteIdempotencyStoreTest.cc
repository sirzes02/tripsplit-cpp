#include "shared/idempotency/SqliteIdempotencyStore.h"

#include <chrono>
#include <memory>
#include <utility>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "support/FixedClock.h"
#include "support/TestDatabase.h"

// Integration tests: SqliteIdempotencyStore against the real schema (see test_main.cc).

namespace {

using tripsplit::shared::SqliteIdempotencyStore;
using tripsplit::shared::StoredResponse;
using tripsplit::testsupport::clearTable;
using tripsplit::testsupport::FixedClock;
using tripsplit::testsupport::kTestDbClientName;

const std::chrono::sys_seconds kNow = std::chrono::sys_days{std::chrono::year{2027} / 1 / 1};
constexpr std::chrono::hours kRetention{24};

SqliteIdempotencyStore makeStore(std::shared_ptr<FixedClock> clock = std::make_shared<FixedClock>(kNow)) {
    clearTable("idempotency_keys");
    return SqliteIdempotencyStore(std::move(clock), kRetention, kTestDbClientName);
}

StoredResponse makeResponse() {
    return StoredResponse{
        .status = 201,
        .contentType = "application/json; charset=utf-8",
        .body = R"({"id":"trip-1"})",
        .headers = {{"ETag", "\"1\""}},
    };
}

} // namespace

DROGON_TEST(SqliteIdempotencyStoreReservesEachKeyOnce) {
    auto store = makeStore();

    CHECK(drogon::sync_wait(store.reserve("key-1", "print")));
    CHECK(!drogon::sync_wait(store.reserve("key-1", "print")));
    CHECK(drogon::sync_wait(store.reserve("key-2", "print")));
}

DROGON_TEST(SqliteIdempotencyStoreFindsReservedKeyWithoutResponse) {
    auto store = makeStore();
    (void)drogon::sync_wait(store.reserve("key-1", "print"));

    const auto record = drogon::sync_wait(store.find("key-1"));

    REQUIRE(record.has_value());
    CHECK(record->fingerprint == "print");
    CHECK(!record->response.has_value());
}

DROGON_TEST(SqliteIdempotencyStoreSavesCompletedResponse) {
    auto store = makeStore();
    (void)drogon::sync_wait(store.reserve("key-1", "print"));

    drogon::sync_wait(store.complete("key-1", makeResponse()));
    const auto record = drogon::sync_wait(store.find("key-1"));

    REQUIRE(record.has_value());
    REQUIRE(record->response.has_value());
    CHECK(record->response->status == 201);
    CHECK(record->response->contentType == "application/json; charset=utf-8");
    CHECK(record->response->body == R"({"id":"trip-1"})");
    CHECK(record->response->headers.at("ETag") == "\"1\"");
}

DROGON_TEST(SqliteIdempotencyStoreReleaseFreesTheKey) {
    auto store = makeStore();
    (void)drogon::sync_wait(store.reserve("key-1", "print"));

    drogon::sync_wait(store.release("key-1"));

    CHECK(!drogon::sync_wait(store.find("key-1")).has_value());
    CHECK(drogon::sync_wait(store.reserve("key-1", "print")));
}

DROGON_TEST(SqliteIdempotencyStoreFindReturnsNulloptForUnknownKey) {
    auto store = makeStore();

    CHECK(!drogon::sync_wait(store.find("missing")).has_value());
}

DROGON_TEST(SqliteIdempotencyStoreForgetsExpiredKeys) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto store = makeStore(clock);
    (void)drogon::sync_wait(store.reserve("key-1", "print"));

    clock->advance(kRetention + std::chrono::seconds{1});
    (void)drogon::sync_wait(store.reserve("key-2", "print")); // reserving purges expired keys

    CHECK(!drogon::sync_wait(store.find("key-1")).has_value());
}

DROGON_TEST(SqliteIdempotencyStoreKeepsKeysWithinRetention) {
    const auto clock = std::make_shared<FixedClock>(kNow);
    auto store = makeStore(clock);
    (void)drogon::sync_wait(store.reserve("key-1", "print"));

    clock->advance(kRetention - std::chrono::seconds{1});

    CHECK(!drogon::sync_wait(store.reserve("key-1", "print")));
}
