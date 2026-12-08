#include "api/ErrorResponses.h"

#include <memory>
#include <string>

#include <drogon/HttpResponse.h>
#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/json/JsonText.h"

namespace {

using tripsplit::api::applyStandardErrorBody;
using tripsplit::api::makeErrorResponse;

// The response body parsed as JSON (null if it is not JSON).
Json::Value bodyOf(const drogon::HttpResponsePtr& response) {
    return tripsplit::shared::parseJson(response->body()).value_or(Json::Value());
}

// The "error.code" of the standard body that applyStandardErrorBody gives a plain-text response with this status.
std::string standardCodeFor(drogon::HttpStatusCode status) {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setStatusCode(status);
    response->setBody("plain text from Drogon");
    applyStandardErrorBody(response);

    return bodyOf(response)["error"]["code"].asString();
}

} // namespace

// makeErrorResponse

DROGON_TEST(ErrorResponsesBuildsStandardBody) {
    const auto response = makeErrorResponse(drogon::k400BadRequest, "validation_error", "name is required");
    const auto body = bodyOf(response);

    CHECK(response->statusCode() == drogon::k400BadRequest);
    CHECK(response->contentType() == drogon::CT_APPLICATION_JSON);
    CHECK(body["error"]["code"].asString() == "validation_error");
    CHECK(body["error"]["message"].asString() == "name is required");
}

DROGON_TEST(ErrorResponsesDescribesDrogonStatuses) {
    const auto notFound = makeErrorResponse(drogon::k404NotFound);

    CHECK(notFound->statusCode() == drogon::k404NotFound);
    CHECK(bodyOf(notFound)["error"]["code"].asString() == "not_found");
    CHECK(bodyOf(notFound)["error"]["message"].asString() == "route not found");
}

// applyStandardErrorBody

DROGON_TEST(ErrorResponsesConvertsPlainErrorsKeepingTheStatus) {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setStatusCode(drogon::k405MethodNotAllowed);
    response->setBody("<html>405</html>");

    applyStandardErrorBody(response);

    CHECK(response->statusCode() == drogon::k405MethodNotAllowed);
    CHECK(response->contentType() == drogon::CT_APPLICATION_JSON);
    CHECK(bodyOf(response)["error"]["code"].asString() == "method_not_allowed");
}

DROGON_TEST(ErrorResponsesMapsEachStatusToItsCode) {
    CHECK(standardCodeFor(drogon::k404NotFound) == "not_found");
    CHECK(standardCodeFor(drogon::k405MethodNotAllowed) == "method_not_allowed");
    CHECK(standardCodeFor(drogon::k413RequestEntityTooLarge) == "payload_too_large");
    CHECK(standardCodeFor(drogon::k500InternalServerError) == "internal_error");
    CHECK(standardCodeFor(drogon::k503ServiceUnavailable) == "internal_error");
    CHECK(standardCodeFor(drogon::k400BadRequest) == "bad_request");
    CHECK(standardCodeFor(drogon::k431RequestHeaderFieldsTooLarge) == "bad_request");
}

DROGON_TEST(ErrorResponsesLeavesJsonErrorsUntouched) {
    const auto response = makeErrorResponse(drogon::k404NotFound, "not_found", "trip not found");

    applyStandardErrorBody(response);

    CHECK(bodyOf(response)["error"]["message"].asString() == "trip not found");
}

DROGON_TEST(ErrorResponsesLeavesSuccessfulResponsesUntouched) {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setBody("ok");

    applyStandardErrorBody(response);

    CHECK(response->statusCode() == drogon::k200OK);
    CHECK(std::string(response->body()) == "ok");
}
