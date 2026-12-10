#include "features/health/api/controllers/HealthController.h"

#include <memory>
#include <utility>

#include <json/value.h>

#include "api/openapi/Schema.h"
#include "app/BuildInfo.h"

namespace tripsplit::health {

HealthController::HealthController(std::shared_ptr<CheckReadinessUseCase> checkReadiness)
    : checkReadiness_(std::move(checkReadiness)) {}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Drogon routes call member functions
drogon::Task<drogon::HttpResponsePtr> HealthController::live(drogon::HttpRequestPtr /*request*/) {
    Json::Value body;
    body["status"] = "ok";
    body["service"] = "tripsplit";
    body["version"] = app::kVersion;
    body["commit"] = app::kCommit;

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> HealthController::ready(drogon::HttpRequestPtr /*request*/) {
    const Readiness readiness = co_await checkReadiness_->execute();

    Json::Value body;
    body["status"] = readiness.isReady() ? "ready" : "not_ready";
    body["checks"]["database"] = readiness.databaseReachable ? "ok" : "failing";

    auto response = drogon::HttpResponse::newHttpJsonResponse(body);

    if (!readiness.isReady()) {
        response->setStatusCode(drogon::k503ServiceUnavailable);
    }

    co_return response;
}

api::openapi::Tag HealthController::documentation() {
    using api::openapi::Operation;
    using api::openapi::Schema;

    const auto readiness =
        Schema::object("Whether the server can serve requests")
            .property("status", Schema::string("ready when every check is ok").oneOf({"ready", "not_ready"}))
            .property("checks",
                      Schema::object("Each dependency the server needs")
                          .property("database",
                                    Schema::string("The SQLite database answers a query").oneOf({"ok", "failing"})));

    return {
        .name = "Health",
        .description = "For load balancers and orchestrators: is the server up, and can it serve requests",
        .operations =
            {
                Operation::get("getLiveness", "/health", "Liveness")
                    .describe("The process is up and answering. It does not touch the database.")
                    .returns(drogon::k200OK, "The server is up",
                             Schema::object("The running server")
                                 .property("status", Schema::string("Always ok").oneOf({"ok"}))
                                 .property("service", Schema::string("Name of the service").oneOf({"tripsplit"}))
                                 .property("version", Schema::string("Version of the server"))
                                 .property("commit", Schema::string("Short git hash the server was built from"))),
                Operation::get("getReadiness", "/health/ready", "Readiness")
                    .returns(drogon::k200OK, "Every dependency is available", readiness)
                    .returns(drogon::k503ServiceUnavailable, "A dependency is failing; see checks", readiness),
            },
    };
}

} // namespace tripsplit::health
