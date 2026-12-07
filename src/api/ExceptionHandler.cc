#include "api/ExceptionHandler.h"

#include <string>

#include <trantor/utils/Logger.h>

#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"

namespace tripsplit::api {

namespace {

drogon::HttpResponsePtr makeErrorResponse(drogon::HttpStatusCode status, const std::string& code,
                                          const std::string& message) {
    Json::Value body;
    body["error"]["code"] = code;
    body["error"]["message"] = message;

    auto response = drogon::HttpResponse::newHttpJsonResponse(body);
    response->setStatusCode(status);

    return response;
}

} // namespace

void handleException(const std::exception& exception, const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    if (const auto* error = dynamic_cast<const shared::ValidationError*>(&exception)) {
        callback(makeErrorResponse(drogon::k400BadRequest, error->code(), error->what()));
        return;
    }

    if (const auto* error = dynamic_cast<const shared::NotFoundError*>(&exception)) {
        callback(makeErrorResponse(drogon::k404NotFound, error->code(), error->what()));
        return;
    }

    // Unexpected errors (database, bugs): log the details, never send them to the client.
    LOG_ERROR << request->methodString() << " " << request->path() << " failed: " << exception.what();
    callback(makeErrorResponse(drogon::k500InternalServerError, "internal_error", "Something went wrong"));
}

} // namespace tripsplit::api
