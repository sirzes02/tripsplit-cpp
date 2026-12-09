#include "features/health/api/controllers/HealthController.h"

#include <memory>
#include <utility>

#include <json/value.h>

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

} // namespace tripsplit::health
