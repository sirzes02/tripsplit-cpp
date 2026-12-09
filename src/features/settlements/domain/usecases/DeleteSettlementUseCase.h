#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/settlements/domain/repositories/SettlementRepository.h"

namespace tripsplit::settlements {

class DeleteSettlementUseCase {
public:
    explicit DeleteSettlementUseCase(std::shared_ptr<SettlementRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to delete whatever is stored.
    [[nodiscard]] drogon::Task<> execute(std::string tripId, std::string settlementId,
                                         std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<SettlementRepository> repository_;
};

} // namespace tripsplit::settlements
