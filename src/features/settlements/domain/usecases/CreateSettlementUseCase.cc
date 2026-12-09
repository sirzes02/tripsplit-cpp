#include "features/settlements/domain/usecases/CreateSettlementUseCase.h"

#include <memory>
#include <utility>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "features/settlements/domain/validators/SettlementValidator.h"

namespace tripsplit::settlements {

CreateSettlementUseCase::CreateSettlementUseCase(std::shared_ptr<SettlementRepository> respository)
    : repository_(std::move(respository)) {}

drogon::Task<Settlement> CreateSettlementUseCase::execute(std::string tripId, NewSettlement newSettlement) const {
    NewSettlement settlement = SettlementValidator::validate(std::move(newSettlement));

    co_return co_await repository_->create(std::move(tripId), std::move(settlement));
}

} // namespace tripsplit::settlements
