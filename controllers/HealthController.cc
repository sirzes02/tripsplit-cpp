#include "HealthController.h"

void HealthController::health(const drogon::HttpRequestPtr& _,
                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    Json::Value body;
    body["status"] = "ok";
    body["service"] = "tripsplit";

    callback(drogon::HttpResponse::newHttpJsonResponse(body));
}
