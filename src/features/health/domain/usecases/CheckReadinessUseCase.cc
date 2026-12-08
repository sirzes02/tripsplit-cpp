#include "features/health/domain/usecases/CheckReadinessUseCase.h"

#include <memory>
#include <utility>

namespace tripsplit::health {

CheckReadinessUseCase::CheckReadinessUseCase(std::shared_ptr<DatabaseCheck> databaseCheck)
    : databaseCheck_(std::move(databaseCheck)) {}

drogon::Task<Readiness> CheckReadinessUseCase::execute() const {
    const bool databaseReachable = co_await databaseCheck_->isReachable();

    co_return Readiness{.databaseReachable = databaseReachable};
}

} // namespace tripsplit::health
