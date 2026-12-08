#pragma once

#include <memory>

#include <drogon/HttpController.h>

#include "features/health/domain/usecases/CheckReadinessUseCase.h"

namespace tripsplit::health {

class HealthController : public drogon::HttpController<HealthController, false> {
public:
    explicit HealthController(std::shared_ptr<CheckReadinessUseCase> checkReadiness);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(HealthController::live, "/health", drogon::Get);
    ADD_METHOD_TO(HealthController::ready, "/health/ready", drogon::Get);
    METHOD_LIST_END

    // Liveness: the process is up and answering. Never touches the database.
    drogon::Task<drogon::HttpResponsePtr> live(drogon::HttpRequestPtr request);
    // Readiness: 200 when every dependency is available, 503 otherwise.
    drogon::Task<drogon::HttpResponsePtr> ready(drogon::HttpRequestPtr request);

private:
    std::shared_ptr<CheckReadinessUseCase> checkReadiness_;
};

} // namespace tripsplit::health
