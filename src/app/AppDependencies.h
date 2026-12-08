#pragma once

#include <memory>

#include "api/idempotency/IdempotentRequests.h"
#include "features/health/domain/checks/DatabaseCheck.h"
#include "features/health/domain/usecases/CheckReadinessUseCase.h"
#include "features/trips/domain/repositories/TripRepository.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/DeleteTripUseCase.h"
#include "features/trips/domain/usecases/GetTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"
#include "features/trips/domain/usecases/UpdateTripUseCase.h"
#include "shared/idempotency/IdempotencyStore.h"
#include "shared/time/Clock.h"

namespace tripsplit::app {

// Builds repositories and use cases once; main.cc creates the controllers from it.
class AppDependencies {
public:
    AppDependencies();

    [[nodiscard]] std::shared_ptr<trips::ListTripsUseCase> listTripsUseCase() const { return listTripsUseCase_; }
    [[nodiscard]] std::shared_ptr<trips::CreateTripUseCase> createTripUseCase() const { return createTripUseCase_; }
    [[nodiscard]] std::shared_ptr<trips::GetTripUseCase> getTripUseCase() const { return getTripUseCase_; }
    [[nodiscard]] std::shared_ptr<trips::UpdateTripUseCase> updateTripUseCase() const { return updateTripUseCase_; }
    [[nodiscard]] std::shared_ptr<trips::DeleteTripUseCase> deleteTripUseCase() const { return deleteTripUseCase_; }
    [[nodiscard]] std::shared_ptr<api::IdempotentRequests> idempotentRequests() const { return idempotentRequests_; }
    [[nodiscard]] std::shared_ptr<health::CheckReadinessUseCase> checkReadinessUseCase() const {
        return checkReadinessUseCase_;
    }

private:
    // Members are built in this order: the clock first, since the repositories use it
    std::shared_ptr<const shared::Clock> clock_;
    std::shared_ptr<shared::IdempotencyStore> idempotencyStore_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;
    std::shared_ptr<trips::TripRepository> tripRepository_;
    std::shared_ptr<trips::ListTripsUseCase> listTripsUseCase_;
    std::shared_ptr<trips::CreateTripUseCase> createTripUseCase_;
    std::shared_ptr<trips::GetTripUseCase> getTripUseCase_;
    std::shared_ptr<trips::UpdateTripUseCase> updateTripUseCase_;
    std::shared_ptr<trips::DeleteTripUseCase> deleteTripUseCase_;
    std::shared_ptr<health::DatabaseCheck> databaseCheck_;
    std::shared_ptr<health::CheckReadinessUseCase> checkReadinessUseCase_;
};

} // namespace tripsplit::app
