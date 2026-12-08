#pragma once

#include <memory>

#include "features/trips/domain/repositories/TripRepository.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/DeleteTripUseCase.h"
#include "features/trips/domain/usecases/GetTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"
#include "features/trips/domain/usecases/UpdateTripUseCase.h"

namespace tripsplit::trips {

// The use cases of the trips feature, all built on one repository. AppDependencies builds it once and TripsController
// receives it whole, so a new use case does not grow every constructor in between.
struct TripUseCases {
    explicit TripUseCases(const std::shared_ptr<TripRepository>& repository)
        : create(repository), list(repository), get(repository), update(repository), remove(repository) {}

    CreateTripUseCase create;
    ListTripsUseCase list;
    GetTripUseCase get;
    UpdateTripUseCase update;
    DeleteTripUseCase remove;
};

} // namespace tripsplit::trips
