#pragma once

#include <memory>
#include <string>

#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"

namespace tripsplit::settlements {

class GetSettlementUseCase {
public:
    explicit GetSettlementUseCase(std::shared_ptr<SettlementRepository> repository);

    [[nodiscard]] drogon::Task<Settlement> execute(std::string tripId, std::string settlementId) const;

private:
    std::shared_ptr<SettlementRepository> repository_;
};

} // namespace tripsplit::settlements
