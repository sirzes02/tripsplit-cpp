#include "shared/db/SqlitePragmas.h"

#include <string>

#include <drogon/drogon_test.h>
#include <drogon/orm/Row.h>

#include "support/TestDatabase.h"

// Integration tests: the test database is created by SqliteMigrator and its DB client runs sqliteConnectionPragmas(),
// the same as the server (see test_main.cc).

namespace {

using tripsplit::testsupport::testDbClient;

// Row::at(0) is ambiguous (index vs column name), so the column index uses this constant.
constexpr drogon::orm::Row::SizeType kFirstColumn = 0;

std::string pragmaValue(const std::string& pragma) {
    const auto result = testDbClient()->execSqlSync("PRAGMA " + pragma);

    return result.at(0).at(kFirstColumn).as<std::string>();
}

} // namespace

DROGON_TEST(SqliteDatabaseUsesWalJournal) {
    CHECK(pragmaValue("journal_mode") == "wal");
}

DROGON_TEST(SqliteConnectionsEnforceForeignKeys) {
    CHECK(pragmaValue("foreign_keys") == "1");
}

DROGON_TEST(SqliteConnectionsWaitForLocks) {
    CHECK(pragmaValue("busy_timeout") == "5000");
}

DROGON_TEST(SqliteConnectionsUseNormalSync) {
    CHECK(pragmaValue("synchronous") == "1"); // 0 OFF, 1 NORMAL, 2 FULL
}
