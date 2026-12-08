#pragma once

#include <memory>

#include <drogon/utils/coroutine.h>

#include "features/health/domain/checks/DatabaseCheck.h"
#include "features/health/domain/models/Readiness.h"

namespace tripsplit::health {

class CheckReadinessUseCase {
public:
    explicit CheckReadinessUseCase(std::shared_ptr<DatabaseCheck> databaseCheck);

    [[nodiscard]] drogon::Task<Readiness> execute() const;

private:
    std::shared_ptr<DatabaseCheck> databaseCheck_;
};

} // namespace tripsplit::health
