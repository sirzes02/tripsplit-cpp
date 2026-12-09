#include "features/settlements/domain/usecases/DeleteSettlementUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::settlements {

DeleteSettlementUseCase::DeleteSettlementUseCase(std::shared_ptr<SettlementRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<> DeleteSettlementUseCase::execute(std::string tripId, std::string settlementId,
                                                std::optional<std::int64_t> expectedVersion) const {
    const bool removed = co_await repository_->remove(std::move(tripId), std::move(settlementId), expectedVersion);

    if (!removed) {
        throw shared::NotFoundError("settlement not found");
    }
}

} // namespace tripsplit::settlements
