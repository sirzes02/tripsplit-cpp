#include "features/settlements/domain/usecases/UpdateSettlementUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "features/settlements/domain/validators/SettlementValidator.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::settlements {

UpdateSettlementUseCase::UpdateSettlementUseCase(std::shared_ptr<SettlementRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<Settlement> UpdateSettlementUseCase::execute(std::string tripId, std::string settlementId,
                                                          NewSettlement changes,
                                                          std::optional<std::int64_t> expectedVersion) const {
    NewSettlement validChanges = SettlementValidator::validate(std::move(changes));
    auto settlement = co_await repository_->update(std::move(tripId), std::move(settlementId), std::move(validChanges),
                                                   expectedVersion);

    if (!settlement) {
        throw shared::NotFoundError("settlement not found");
    }

    co_return std::move(*settlement);
}

} // namespace tripsplit::settlements
