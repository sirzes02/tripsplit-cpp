#include "features/settlements/domain/usecases/ListSettlementsUseCase.h"

#include <memory>
#include <utility>

#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "shared/errors/NotFoundError.h"
#include "shared/pagination/Page.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::settlements {

ListSettlementsUseCase::ListSettlementsUseCase(std::shared_ptr<SettlementRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<shared::Page<Settlement>> ListSettlementsUseCase::execute(std::string tripId,
                                                                       shared::PageRequest request) const {
    const auto limit = request.resolvedLimit();

    // An unknown trip is a 404, not an empty list: the client most likely has a stale or wrong trip id
    if (!co_await repository_->tripExists(tripId)) {
        throw shared::NotFoundError("trip not found");
    }

    co_return co_await repository_->findPage(std::move(tripId), limit, std::move(request.after));
}

} // namespace tripsplit::settlements
