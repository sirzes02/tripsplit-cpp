#include "api/ErrorResponses.h"

#include <functional>
#include <string>

#include <drogon/HttpAppFramework.h>
#include <json/value.h>

#include "shared/json/JsonText.h"

namespace tripsplit::api {

namespace {

struct ErrorDescription {
    std::string code;
    std::string message;
};

Json::Value makeErrorBody(const std::string& code, const std::string& message) {
    Json::Value body;
    body["error"]["code"] = code;
    body["error"]["message"] = message;

    return body;
}

ErrorDescription describe(drogon::HttpStatusCode status) {
    switch (status) {
    case drogon::k404NotFound:
        return {"not_found", "route not found"};
    case drogon::k405MethodNotAllowed:
        return {"method_not_allowed", "method not allowed for this route"};
    case drogon::k413RequestEntityTooLarge:
        return {"payload_too_large", "request body is too large"};
    default:
        break;
    }

    if (static_cast<int>(status) >= 500) {
        return {"internal_error", "something went wrong"};
    }

    return {"bad_request", "the request could not be processed"};
}

} // namespace

drogon::HttpResponsePtr makeErrorResponse(drogon::HttpStatusCode status, const std::string& code,
                                          const std::string& message) {
    auto response = drogon::HttpResponse::newHttpJsonResponse(makeErrorBody(code, message));
    response->setStatusCode(status);

    return response;
}

drogon::HttpResponsePtr makeErrorResponse(drogon::HttpStatusCode status) {
    const auto error = describe(status);

    return makeErrorResponse(status, error.code, error.message);
}

void applyStandardErrorBody(const drogon::HttpResponsePtr& response) {
    if (static_cast<int>(response->statusCode()) < 400 || response->contentType() == drogon::CT_APPLICATION_JSON) {
        return;
    }

    const auto error = describe(response->statusCode());
    response->setBody(shared::toCompactJson(makeErrorBody(error.code, error.message)));
    response->setContentTypeCode(drogon::CT_APPLICATION_JSON);
}

void registerErrorResponses() {
    // Unknown routes get a fresh response per request (a custom 404 page would be one shared object, so per-request
    // headers such as X-Request-Id could not be added to it safely).
    drogon::app().setDefaultHandler(
        [](const drogon::HttpRequestPtr& /*request*/, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
            callback(makeErrorResponse(drogon::k404NotFound));
        });

    // Any other error response that is not JSON yet (405, ...) gets the standard body.
    drogon::app().registerPreSendingAdvice(
        [](const drogon::HttpRequestPtr& /*request*/, const drogon::HttpResponsePtr& response) {
            applyStandardErrorBody(response);
        });
}

} // namespace tripsplit::api
