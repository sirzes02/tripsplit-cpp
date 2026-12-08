#pragma once

#include <string>

#include <drogon/HttpResponse.h>

namespace tripsplit::api {

// Builds the standard error response: { "error": { "code": "...", "message": "..." } }
[[nodiscard]] drogon::HttpResponsePtr makeErrorResponse(drogon::HttpStatusCode status, const std::string& code,
                                                        const std::string& message);

// The standard error response for a status Drogon reports by itself, with the code and message the API uses for it
// (404 not_found, 405 method_not_allowed, 413 payload_too_large, 5xx internal_error, other 4xx bad_request).
[[nodiscard]] drogon::HttpResponsePtr makeErrorResponse(drogon::HttpStatusCode status);

// Gives an error response (4xx/5xx) that is not JSON yet the standard body for its status, keeping the status.
// Leaves successful and JSON responses untouched.
void applyStandardErrorBody(const drogon::HttpResponsePtr& response);

// Makes the errors Drogon generates itself (unknown route, method not allowed, ...) use the standard error body.
// Call once at startup, before drogon::app().run().
void registerErrorResponses();

} // namespace tripsplit::api
