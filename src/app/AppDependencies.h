#pragma once

#include <memory>

#include "api/idempotency/IdempotentRequests.h"
#include "features/expenses/domain/usecases/ExpenseUseCases.h"
#include "features/health/domain/checks/DatabaseCheck.h"
#include "features/health/domain/usecases/CheckReadinessUseCase.h"
#include "features/participants/domain/usecases/ParticipantUseCases.h"
#include "features/settlements/domain/usecases/SettlementUseCases.h"
#include "features/trips/domain/usecases/TripUseCases.h"
#include "shared/idempotency/IdempotencyStore.h"
#include "shared/ids/IdGenerator.h"
#include "shared/time/Clock.h"

namespace tripsplit::app {

// Builds repositories and use cases once; main.cc creates the controllers from it.
class AppDependencies {
public:
    AppDependencies();

    [[nodiscard]] const trips::TripUseCases& tripUseCases() const { return tripUseCases_; }
    [[nodiscard]] const participants::ParticipantUseCases& participantUseCases() const { return participantUseCases_; }
    [[nodiscard]] const expenses::ExpenseUseCases& expenseUseCases() const { return expenseUseCases_; }
    [[nodiscard]] const settlements::SettlementUseCases& settlementUseCases() const { return settlementUseCases_; }

    [[nodiscard]] std::shared_ptr<api::IdempotentRequests> idempotentRequests() const { return idempotentRequests_; }
    [[nodiscard]] std::shared_ptr<health::CheckReadinessUseCase> checkReadinessUseCase() const {
        return checkReadinessUseCase_;
    }

private:
    // Members are built in this order: the clock and the id generator first, since the repositories use them
    std::shared_ptr<const shared::Clock> clock_;
    std::shared_ptr<shared::IdGenerator> idGenerator_;
    std::shared_ptr<shared::IdempotencyStore> idempotencyStore_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;

    trips::TripUseCases tripUseCases_;
    participants::ParticipantUseCases participantUseCases_;
    expenses::ExpenseUseCases expenseUseCases_;
    settlements::SettlementUseCases settlementUseCases_;

    std::shared_ptr<health::DatabaseCheck> databaseCheck_;
    std::shared_ptr<health::CheckReadinessUseCase> checkReadinessUseCase_;
};

} // namespace tripsplit::app
