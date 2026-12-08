#include "api/ExceptionHandler.h"

#include <string>

#include <trantor/utils/Logger.h>

#include "api/ErrorResponses.h"
#include "api/logging/RequestLogging.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"

namespace tripsplit::api {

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

    if (const auto* error = dynamic_cast<const shared::ConflictError*>(&exception)) {
        callback(makeErrorResponse(drogon::k409Conflict, error->code(), error->what()));
        return;
    }

    if (const auto* error = dynamic_cast<const shared::VersionConflictError*>(&exception)) {
        callback(makeErrorResponse(drogon::k412PreconditionFailed, error->code(), error->what()));
        return;
    }

    // Unexpected errors (database, bugs): log the details, never send them to the client.
    LOG_ERROR << "[" << requestIdOf(request) << "] " << request->methodString() << " " << request->path()
              << " failed: " << exception.what();
    callback(makeErrorResponse(drogon::k500InternalServerError, "internal_error", "Something went wrong"));
}

} // namespace tripsplit::api
