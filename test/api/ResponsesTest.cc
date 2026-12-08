#include "api/Responses.h"

#include <drogon/drogon_test.h>
#include <json/value.h>

DROGON_TEST(ResponsesVersionedResponseHasBodyAndETag) {
    Json::Value body;
    body["id"] = "abc";

    const auto response = tripsplit::api::makeVersionedResponse(body, 3);

    CHECK(response->getStatusCode() == drogon::k200OK);
    CHECK(response->getHeader("ETag") == "\"3\"");
    REQUIRE(response->getJsonObject() != nullptr);
    CHECK((*response->getJsonObject())["id"].asString() == "abc");
}

DROGON_TEST(ResponsesVersionedResponseUsesGivenStatus) {
    const auto response = tripsplit::api::makeVersionedResponse(Json::Value(Json::objectValue), 1, drogon::k201Created);

    CHECK(response->getStatusCode() == drogon::k201Created);
}

DROGON_TEST(ResponsesNoContentResponseIs204) {
    const auto response = tripsplit::api::makeNoContentResponse();

    CHECK(response->getStatusCode() == drogon::k204NoContent);
    CHECK(response->body().empty());
}
