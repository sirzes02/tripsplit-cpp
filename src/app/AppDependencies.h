#pragma once

#include <memory>

#include "features/trips/domain/repositories/TripRepository.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"

namespace tripsplit::app {

// Builds repositories and use cases once; main.cc creates the controllers from it.
class AppDependencies {
public:
    AppDependencies();

    [[nodiscard]] std::shared_ptr<trips::CreateTripUseCase> createTripUseCase() const { return createTripUseCase_; }

private:
    std::shared_ptr<trips::TripRepository> tripRepository_;
    std::shared_ptr<trips::CreateTripUseCase> createTripUseCase_;
};

} // namespace tripsplit::app
