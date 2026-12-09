#include "features/settlements/domain/usecases/GetSettlementUseCase.h"

#include <memory>
#include <string>
#include <utility>

#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::settlements {

GetSettlementUseCase::GetSettlementUseCase(std::shared_ptr<SettlementRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<Settlement> GetSettlementUseCase::execute(std::string tripId, std::string settlementId) const {
    auto settlement = co_await repository_->findById(std::move(tripId), std::move(settlementId));

    if (!settlement) {
        throw shared::NotFoundError("settlement not found");
    }

    co_return std::move(*settlement);
}

} // namespace tripsplit::settlements
