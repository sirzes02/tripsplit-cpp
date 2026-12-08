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

} // namespace tripsplit::testsupport
