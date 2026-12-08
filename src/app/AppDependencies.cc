#include "app/AppDependencies.h"

#include <chrono>
#include <memory>

#include "features/health/data/checks/SqliteDatabaseCheck.h"
#include "features/health/domain/usecases/CheckReadinessUseCase.h"
#include "features/trips/data/repositories/SqliteTripRepository.h"
#include "features/users/data/repositories/SqliteUserRepository.h"
#include "shared/idempotency/SqliteIdempotencyStore.h"
#include "shared/time/SystemClock.h"

namespace tripsplit::app {

namespace {

// How long an Idempotency-Key is remembered: long enough for any client retry
constexpr std::chrono::hours kIdempotencyRetention{24};

} // namespace

AppDependencies::AppDependencies()
    : clock_(std::make_shared<shared::SystemClock>()),
      idempotencyStore_(std::make_shared<shared::SqliteIdempotencyStore>(clock_, kIdempotencyRetention)),
      idempotentRequests_(std::make_shared<api::IdempotentRequests>(idempotencyStore_)),

      tripUseCases_(std::make_shared<trips::SqliteTripRepository>(clock_)),
      userUseCases_(std::make_shared<users::SqliteUserRepository>(clock_)),

      databaseCheck_(std::make_shared<health::SqliteDatabaseCheck>()),
      checkReadinessUseCase_(std::make_shared<health::CheckReadinessUseCase>(databaseCheck_)) {}

} // namespace tripsplit::app
