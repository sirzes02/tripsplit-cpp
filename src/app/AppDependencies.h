#pragma once

#include <memory>

#include "features/trips/domain/repositories/TripRepository.h"
#include "features/trips/domain/usecases/CreateTripUseCase.h"
#include "features/trips/domain/usecases/DeleteTripUseCase.h"
#include "features/trips/domain/usecases/GetTripUseCase.h"
#include "features/trips/domain/usecases/ListTripsUseCase.h"
#include "features/trips/domain/usecases/UpdateTripUseCase.h"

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

private:
    std::shared_ptr<trips::TripRepository> tripRepository_;
    std::shared_ptr<trips::ListTripsUseCase> listTripsUseCase_;
    std::shared_ptr<trips::CreateTripUseCase> createTripUseCase_;
    std::shared_ptr<trips::GetTripUseCase> getTripUseCase_;
    std::shared_ptr<trips::UpdateTripUseCase> updateTripUseCase_;
    std::shared_ptr<trips::DeleteTripUseCase> deleteTripUseCase_;
};

} // namespace tripsplit::app
