#include <memory>

#include <drogon/drogon.h>

#include "api/ExceptionHandler.h"
#include "app/AppDependencies.h"
#include "features/trips/api/controllers/TripsController.h"
int main() {
    drogon::app().loadConfigFile("config.json");

    const tripsplit::app::AppDependencies dependencies;
    drogon::app().registerController(std::make_shared<tripsplit::trips::TripsController>(
        dependencies.createTripUseCase(), dependencies.listTripsUseCase(), dependencies.getTripUseCase(),
        dependencies.updateTripUseCase(), dependencies.deleteTripUseCase()));
    drogon::app().setExceptionHandler(tripsplit::api::handleException);

    drogon::app().run();
    return 0;
}
