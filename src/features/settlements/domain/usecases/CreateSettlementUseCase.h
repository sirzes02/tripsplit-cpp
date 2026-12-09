#pragma once

#include <memory>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"

namespace tripsplit::settlements {

class CreateSettlementUseCase {
public:
    explicit CreateSettlementUseCase(std::shared_ptr<SettlementRepository> repository);

    // Throws shared::NotFoundError("trip not found") when the trip does not exist.
    [[nodiscard]] drogon::Task<Settlement> execute(std::string tripId, NewSettlement newSettlement) const;

private:
    std::shared_ptr<SettlementRepository> repository_;
};

} // namespace tripsplit::settlements
