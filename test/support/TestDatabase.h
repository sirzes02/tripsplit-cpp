#pragma once

#include <string>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/DbClient.h>

namespace tripsplit::testsupport {

// Name of the DB client that test_main.cc registers: a temporary SQLite file with every migration applied.
inline constexpr auto kTestDbClientName = "test";

inline drogon::orm::DbClientPtr testDbClient() {
    return drogon::app().getDbClient(kTestDbClientName);
}

// Integration tests share the database: call this at the start of each test so it does not see other tests' rows.
inline void clearTable(const std::string& table) {
    testDbClient()->execSqlSync("DELETE FROM " + table);
}

// Rows inserted straight into the database, for tests that need them to exist (or need a fixed created_at to test
// ordering) without going through a repository. createdAt is also stored as updated_at.
inline constexpr auto kStoredAt = "2026-01-01T10:00:00Z";

inline void insertTrip(const std::string& tripId, const std::string& createdAt = kStoredAt) {
    testDbClient()->execSqlSync(
        "INSERT INTO trips (id, name, destination, start_date, end_date, created_at, updated_at) "
        "VALUES (?, 'Trip', 'Somewhere', '2027-01-10', '2027-01-15', ?, ?)",
        tripId, createdAt, createdAt);
}

inline void insertParticipant(const std::string& participantId, const std::string& tripId,
                              const std::string& createdAt = kStoredAt) {
    testDbClient()->execSqlSync("INSERT INTO participants (id, trip_id, name, created_at, updated_at) "
                                "VALUES (?, ?, 'Participant', ?, ?)",
                                participantId, tripId, createdAt, createdAt);
}

} // namespace tripsplit::testsupport
