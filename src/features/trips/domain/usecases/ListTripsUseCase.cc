#include "features/trips/domain/usecases/ListTripsUseCase.h"

#include <memory>
#include <utility>
#include <vector>

#include "features/trips/domain/models/Trip.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

ListTripsUseCase::ListTripsUseCase(std::shared_ptr<TripRepository> repository) : repository_(std::move(repository)) {}

drogon::Task<std::vector<Trip>> ListTripsUseCase::execute() const {
    co_return co_await repository_->findAll();
}

} // namespace tripsplit::trips
