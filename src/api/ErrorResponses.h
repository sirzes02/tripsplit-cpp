#pragma once

#include <string>

#include <drogon/HttpResponse.h>

namespace tripsplit::api {

// Builds the standard error response: { "error": { "code": "...", "message": "..." } }
[[nodiscard]] drogon::HttpResponsePtr makeErrorResponse(drogon::HttpStatusCode status, const std::string& code,
                                                        const std::string& message);

// Makes the errors Drogon generates itself (unknown route, method not allowed, ...) use the standard error body.
// Call once at startup, before drogon::app().run().
void registerErrorResponses();

} // namespace tripsplit::api
