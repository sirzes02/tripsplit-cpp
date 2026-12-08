#include "app/AppDependencies.h"

#include <memory>

#include "features/health/data/checks/SqliteDatabaseCheck.h"
#include "features/health/domain/usecases/CheckReadinessUseCase.h"
#include "features/trips/data/repositories/SqliteTripRepository.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/DeleteTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"
#include "features/trips/domain/usecases/UpdateTripUseCase.h"
#include "shared/time/SystemClock.h"

namespace tripsplit::app {

AppDependencies::AppDependencies()
    : clock_(std::make_shared<shared::SystemClock>()),
      tripRepository_(std::make_shared<trips::SqliteTripRepository>(clock_)),
      listTripsUseCase_(std::make_shared<trips::ListTripsUseCase>(tripRepository_)),
      createTripUseCase_(std::make_shared<trips::CreateTripUseCase>(tripRepository_)),
      getTripUseCase_(std::make_shared<trips::GetTripUseCase>(tripRepository_)),
      updateTripUseCase_(std::make_shared<trips::UpdateTripUseCase>(tripRepository_)),
      deleteTripUseCase_(std::make_shared<trips::DeleteTripUseCase>(tripRepository_)),
      databaseCheck_(std::make_shared<health::SqliteDatabaseCheck>()),
      checkReadinessUseCase_(std::make_shared<health::CheckReadinessUseCase>(databaseCheck_)) {}

} // namespace tripsplit::app
