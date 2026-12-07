#include "app/AppDependencies.h"

#include <memory>

#include "features/trips/data/repositories/SqliteTripRepository.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"

namespace tripsplit::app {

AppDependencies::AppDependencies()
    : tripRepository_(std::make_shared<trips::SqliteTripRepository>()),
      listTripsUseCase_(std::make_shared<trips::ListTripsUseCase>(tripRepository_)),
      createTripUseCase_(std::make_shared<trips::CreateTripUseCase>(tripRepository_)),
      getTripUseCase_(std::make_shared<trips::GetTripUseCase>(tripRepository_)) {}

} // namespace tripsplit::app
