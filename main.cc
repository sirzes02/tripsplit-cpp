#include <exception>
#include <filesystem>
#include <iostream>

#include <drogon/drogon.h>
#include <trantor/utils/Logger.h>

#include "api/ErrorResponses.h"
#include "api/ExceptionHandler.h"
#include "api/logging/RequestLogging.h"
#include "app/ApiControllers.h"
#include "app/AppConfig.h"
#include "app/AppDependencies.h"
#include "app/ProjectDirectory.h"
#include "features/expenses/api/controllers/ExpensesController.h"
#include "features/health/api/controllers/HealthController.h"
#include "features/participants/api/controllers/ParticipantsController.h"
#include "features/settlements/api/controllers/SettlementsController.h"
#include "features/trips/api/controllers/TripsController.h"
#include "shared/db/SqliteMigrator.h"

namespace {

constexpr auto kConfigPath = "config.json";
constexpr auto kMigrationsDirectory = "db/migrations";

// Development builds started from build/<preset>/ (an IDE's run button) move to the project folder first
void moveToProjectDirectory() {
#ifdef TRIPSPLIT_PROJECT_DIR
    const auto directory =
        tripsplit::app::projectDirectoryToUse(std::filesystem::current_path(), kConfigPath, TRIPSPLIT_PROJECT_DIR);

    if (directory) {
        LOG_INFO << "No " << kConfigPath << " in " << std::filesystem::current_path().string()
                 << ": running from the project folder " << directory->string();
        std::filesystem::current_path(*directory);
    }
#endif
}

int runServer() {
    try {
        moveToProjectDirectory();
        const auto config = tripsplit::app::AppConfig::load(kConfigPath);
        drogon::app().loadConfigJson(config.drogonConfig());

        tripsplit::shared::SqliteMigrator(config.databasePath(), kMigrationsDirectory).migrate();
    } catch (const std::exception& error) {
        LOG_FATAL << "Startup failed: " << error.what();
        return 1;
    }

    const tripsplit::app::AppDependencies dependencies;
    tripsplit::app::ApiControllers controllers;

    controllers.add<tripsplit::trips::TripsController>(dependencies.tripUseCases(), dependencies.idempotentRequests());
    controllers.add<tripsplit::participants::ParticipantsController>(dependencies.participantUseCases(),
                                                                     dependencies.idempotentRequests());
    controllers.add<tripsplit::expenses::ExpensesController>(dependencies.expenseUseCases(),
                                                             dependencies.idempotentRequests());
    controllers.add<tripsplit::settlements::SettlementsController>(dependencies.settlementUseCases(),
                                                                   dependencies.idempotentRequests());
    controllers.add<tripsplit::health::HealthController>(dependencies.checkReadinessUseCase());

    // The OpenAPI document must describe exactly the registered routes: a route without its Operation (or the other
    // way round) stops the server here, so the document cannot fall behind the code (docs/adr/0014)
    const auto problems = controllers.addDocs();
    for (const auto& problem : problems) {
        LOG_FATAL << "OpenAPI: " << problem;
    }
    if (!problems.empty()) {
        return 1;
    }

    drogon::app().setExceptionHandler(tripsplit::api::handleException);
    tripsplit::api::registerErrorResponses();
    tripsplit::api::registerRequestLogging();

    drogon::app().run();
    return 0;
}

} // namespace

int main() {
    // Anything that escapes runServer (setting up controllers, the event loop) is reported instead of ending in
    // std::terminate with no message. std::cerr, not LOG_FATAL: the logger itself may be what failed.
    try {
        return runServer();
    } catch (const std::exception& error) {
        std::cerr << "Server failed: " << error.what() << '\n';
    } catch (...) {
        std::cerr << "Server failed with an unknown error\n";
    }

    return 1;
}
