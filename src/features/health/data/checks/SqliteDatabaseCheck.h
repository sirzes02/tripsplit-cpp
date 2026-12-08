#pragma once

#include <string>

#include "features/health/domain/checks/DatabaseCheck.h"

namespace tripsplit::health {

class SqliteDatabaseCheck final : public DatabaseCheck {
public:
    explicit SqliteDatabaseCheck(std::string dbClientName = "default");

    drogon::Task<bool> isReachable() const override;

private:
    std::string dbClientName_;
};

} // namespace tripsplit::health
