#include "api/RequestBody.h"

#include <drogon/HttpRequest.h>
#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/errors/ValidationError.h"

DROGON_TEST(RequestBodyReturnsJsonBody) {
    Json::Value body;
    body["name"] = "Beach trip";
    const auto request = drogon::HttpRequest::newHttpJsonRequest(body);

    CHECK(tripsplit::api::requireJsonBody(request)["name"].asString() == "Beach trip");
}

DROGON_TEST(RequestBodyRejectsMissingBody) {
    const auto request = drogon::HttpRequest::newHttpRequest();

    CHECK_THROWS_AS((void)tripsplit::api::requireJsonBody(request), tripsplit::shared::ValidationError);
}
