#include "features/trips/domain/usecases/ListTripsUseCase.h"

#include <memory>
#include <utility>

namespace tripsplit::trips {

ListTripsUseCase::ListTripsUseCase(std::shared_ptr<TripRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<shared::Page<Trip>> ListTripsUseCase::execute(shared::PageRequest request) const {
    const auto limit = request.resolvedLimit();

    co_return co_await repository_->findPage(limit, std::move(request.after));
}

} // namespace tripsplit::trips
