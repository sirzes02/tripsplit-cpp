#include "features/health/data/checks/SqliteDatabaseCheck.h"

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "support/TestDatabase.h"

// Integration test: runs SELECT 1 on the test database (see test_main.cc).

namespace {

using tripsplit::health::SqliteDatabaseCheck;
using tripsplit::testsupport::kTestDbClientName;

} // namespace

// isReachable

DROGON_TEST(SqliteDatabaseCheckIsReachableWithTestDatabase) {
    const SqliteDatabaseCheck check(kTestDbClientName);

    CHECK(drogon::sync_wait(check.isReachable()));
}
