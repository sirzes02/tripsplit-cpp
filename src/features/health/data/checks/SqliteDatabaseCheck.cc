#include "features/health/data/checks/SqliteDatabaseCheck.h"

#include <exception>
#include <string>
#include <utility>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/DbClient.h>
#include <trantor/utils/Logger.h>

namespace tripsplit::health {

SqliteDatabaseCheck::SqliteDatabaseCheck(std::string dbClientName) : dbClientName_(std::move(dbClientName)) {}

drogon::Task<bool> SqliteDatabaseCheck::isReachable() const {
    // Resolved on each call: Drogon creates its DB clients inside app().run(), after this object is built.
    const auto client = drogon::app().getDbClient(dbClientName_);

    if (!client) {
        LOG_WARN << "Database check failed: no DB client named \"" << dbClientName_ << "\"";
        co_return false;
    }

    try {
        co_await client->execSqlCoro("SELECT 1");
        co_return true;
    } catch (const std::exception& error) {
        LOG_WARN << "Database check failed: " << error.what();
        co_return false;
    }
}

} // namespace tripsplit::health
