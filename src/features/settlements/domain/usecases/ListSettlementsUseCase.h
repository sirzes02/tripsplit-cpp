#pragma once

#include <memory>

#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "shared/pagination/Page.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::settlements {

class ListSettlementsUseCase {
public:
    explicit ListSettlementsUseCase(std::shared_ptr<SettlementRepository> repository);

    // Throws shared::ValidationError when the requested limit is out of range (see PageRequest) and
    // shared::NotFoundError("trip not found") when the trip does not exist.
    [[nodiscard]] drogon::Task<shared::Page<Settlement>> execute(std::string tripId, shared::PageRequest request) const;

private:
    std::shared_ptr<SettlementRepository> repository_;
};

} // namespace tripsplit::settlements
