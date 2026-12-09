#include "api/ExceptionHandler.h"

#include <array>
#include <optional>
#include <string_view>
#include <utility>

#include <trantor/utils/Logger.h>

#include "api/ErrorResponses.h"
#include "api/logging/RequestLogging.h"
#include "shared/errors/DomainError.h"

namespace tripsplit::api {

namespace {

// The HTTP status of each DomainError code. A new kind of domain error gets one line here; a code missing from the
// table is a bug, answered as an unexpected error (500).
constexpr std::array<std::pair<std::string_view, drogon::HttpStatusCode>, 4> kStatusByCode{{
    {"validation_error", drogon::k400BadRequest},
    {"not_found", drogon::k404NotFound},
    {"conflict", drogon::k409Conflict},
    {"version_conflict", drogon::k412PreconditionFailed},
}};

std::optional<drogon::HttpStatusCode> statusFor(std::string_view code) {
    for (const auto& [knownCode, status] : kStatusByCode) {
        if (knownCode == code) {
            return status;
        }
    }

    return std::nullopt;
}

} // namespace

void handleException(const std::exception& exception, const drogon::HttpRequestPtr& request,
                     const std::function<void(const drogon::HttpResponsePtr&)>& callback) {
    if (const auto* error = dynamic_cast<const shared::DomainError*>(&exception)) {
        if (const auto status = statusFor(error->code())) {
            callback(makeErrorResponse(*status, error->code(), error->what()));
            return;
        }
    }

    // Unexpected errors (database, bugs): log the details, never send them to the client.
    LOG_ERROR << "[" << requestIdOf(request) << "] " << request->methodString() << " " << request->path()
              << " failed: " << exception.what();
    callback(makeErrorResponse(drogon::k500InternalServerError));
}

} // namespace tripsplit::api
