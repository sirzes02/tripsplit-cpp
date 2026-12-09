#include "app/AppDependencies.h"

#include <chrono>
#include <memory>

#include "features/expenses/data/repositories/SqliteExpenseRepository.h"
#include "features/expenses/domain/usecases/ExpenseUseCases.h"
#include "features/health/data/checks/SqliteDatabaseCheck.h"
#include "features/health/domain/usecases/CheckReadinessUseCase.h"
#include "features/participants/data/repositories/SqliteParticipantRepository.h"
#include "features/settlements/data/repositories/SqliteSettlementRepository.h"
#include "features/trips/data/repositories/SqliteTripRepository.h"
#include "shared/idempotency/SqliteIdempotencyStore.h"
#include "shared/ids/UuidV7Generator.h"
#include "shared/time/SystemClock.h"

namespace tripsplit::app {

namespace {

// How long an Idempotency-Key is remembered: long enough for any client retry
constexpr std::chrono::hours kIdempotencyRetention{24};

} // namespace

AppDependencies::AppDependencies()
    : clock_(std::make_shared<shared::SystemClock>()), idGenerator_(std::make_shared<shared::UuidV7Generator>()),
      idempotencyStore_(std::make_shared<shared::SqliteIdempotencyStore>(clock_, kIdempotencyRetention)),
      idempotentRequests_(std::make_shared<api::IdempotentRequests>(idempotencyStore_)),

      tripUseCases_(std::make_shared<trips::SqliteTripRepository>(clock_, idGenerator_)),
      participantUseCases_(std::make_shared<participants::SqliteParticipantRepository>(clock_, idGenerator_)),
      expenseUseCases_(std::make_shared<expenses::SqliteExpenseRepository>(clock_, idGenerator_)),
      settlementUseCases_(std::make_shared<settlements::SqliteSettlementRepository>(clock_, idGenerator_)),

      databaseCheck_(std::make_shared<health::SqliteDatabaseCheck>()),
      checkReadinessUseCase_(std::make_shared<health::CheckReadinessUseCase>(databaseCheck_)) {}

} // namespace tripsplit::app
