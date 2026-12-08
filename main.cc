#include <exception>
#include <memory>

#include <drogon/drogon.h>
#include <trantor/utils/Logger.h>

#include "api/ErrorResponses.h"
#include "api/ExceptionHandler.h"
#include "api/logging/RequestLogging.h"
#include "app/AppConfig.h"
#include "app/AppDependencies.h"
#include "features/health/api/controllers/HealthController.h"
#include "features/trips/api/controllers/TripsController.h"
#include "features/users/api/controllers/UsersController.h"
#include "shared/db/SqliteMigrator.h"

namespace {

constexpr auto kConfigPath = "config.json";
constexpr auto kMigrationsDirectory = "db/migrations";

} // namespace

int main() {
    try {
        const auto config = tripsplit::app::AppConfig::load(kConfigPath);
        drogon::app().loadConfigJson(config.drogonConfig());

        tripsplit::shared::SqliteMigrator(config.databasePath(), kMigrationsDirectory).migrate();
    } catch (const std::exception& error) {
        LOG_FATAL << "Startup failed: " << error.what();
        return 1;
    }

    const tripsplit::app::AppDependencies dependencies;
    drogon::app().registerController(
        std::make_shared<tripsplit::health::HealthController>(dependencies.checkReadinessUseCase()));

    drogon::app().registerController(std::make_shared<tripsplit::trips::TripsController>(
        dependencies.createTripUseCase(), dependencies.listTripsUseCase(), dependencies.getTripUseCase(),
        dependencies.updateTripUseCase(), dependencies.deleteTripUseCase(), dependencies.idempotentRequests()));

    drogon::app().registerController(std::make_shared<tripsplit::users::UsersController>(
        dependencies.createUserUseCase(), dependencies.listUsersUseCase(), dependencies.getUserUseCase(),
        dependencies.updateUserUseCase(), dependencies.deleteUserUseCase(), dependencies.idempotentRequests()));

    drogon::app().setExceptionHandler(tripsplit::api::handleException);
    tripsplit::api::registerErrorResponses();
    tripsplit::api::registerRequestLogging();

    drogon::app().run();
    return 0;
}
