#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"

namespace tripsplit::settlements {

class UpdateSettlementUseCase {
public:
    explicit UpdateSettlementUseCase(std::shared_ptr<SettlementRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to overwrite whatever is stored.
    [[nodiscard]] drogon::Task<Settlement> execute(std::string tripId, std::string settlementId, NewSettlement changes,
                                                   std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<SettlementRepository> repository_;
};

} // namespace tripsplit::settlements
