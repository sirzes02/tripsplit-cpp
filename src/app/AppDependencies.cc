#include "app/AppDependencies.h"

#include <memory>

#include "features/trips/data/repositories/SqliteTripRepository.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"

namespace tripsplit::app {

AppDependencies::AppDependencies()
    : tripRepository_(std::make_shared<trips::SqliteTripRepository>()),
      createTripUseCase_(std::make_shared<trips::CreateTripUseCase>(tripRepository_)) {}

} // namespace tripsplit::app
