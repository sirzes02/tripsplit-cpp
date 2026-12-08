#include "shared/json/JsonText.h"

#include <drogon/drogon_test.h>
#include <json/value.h>

namespace {

using tripsplit::shared::parseJson;
using tripsplit::shared::toCompactJson;

} // namespace

DROGON_TEST(JsonTextWritesOneLineWithoutIndentation) {
    Json::Value json;
    json["error"]["code"] = "not_found";
    json["count"] = 2;

    CHECK(toCompactJson(json) == R"({"count":2,"error":{"code":"not_found"}})");
}

DROGON_TEST(JsonTextRoundTrips) {
    Json::Value json;
    json["name"] = "Bogotá";

    const auto parsed = parseJson(toCompactJson(json));

    REQUIRE(parsed.has_value());
    CHECK((*parsed)["name"].asString() == "Bogotá");
}

DROGON_TEST(JsonTextParsesAnyJsonValue) {
    CHECK(parseJson("[]").value_or(Json::Value()).isArray());
    CHECK(parseJson(R"("Beach trip")").value_or(Json::Value()).isString());
}

DROGON_TEST(JsonTextRejectsInvalidJson) {
    CHECK(!parseJson("{this is not json").has_value());
    CHECK(!parseJson("").has_value());
}
