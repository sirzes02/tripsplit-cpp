#include "api/json/JsonFields.h"

#include <chrono>

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/errors/ValidationError.h"

namespace {

using tripsplit::shared::ValidationError;

Json::Value makeBody() {
    Json::Value json;
    json["name"] = "Beach trip";
    json["count"] = 3;
    json["startDate"] = "2027-01-10";
    json["badDate"] = "2027-02-30";

    return json;
}

} // namespace

// requireObject

DROGON_TEST(JsonFieldsAcceptsObject) {
    CHECK_NOTHROW(tripsplit::api::requireObject(makeBody()));
}

DROGON_TEST(JsonFieldsRejectsNonObject) {
    CHECK_THROWS_AS(tripsplit::api::requireObject(Json::Value(Json::arrayValue)), ValidationError);
    CHECK_THROWS_AS(tripsplit::api::requireObject(Json::Value("text")), ValidationError);
    CHECK_THROWS_AS(tripsplit::api::requireObject(Json::Value()), ValidationError);
}

// requireString

DROGON_TEST(JsonFieldsReadsString) {
    CHECK(tripsplit::api::requireString(makeBody(), "name") == "Beach trip");
}

DROGON_TEST(JsonFieldsRejectsMissingOrNonStringField) {
    CHECK_THROWS_AS((void)tripsplit::api::requireString(makeBody(), "missing"), ValidationError);
    CHECK_THROWS_AS((void)tripsplit::api::requireString(makeBody(), "count"), ValidationError);
}

// requireDate

DROGON_TEST(JsonFieldsReadsDate) {
    using namespace std::chrono;
    const year_month_day expected{year{2027}, January, day{10}};

    CHECK(tripsplit::api::requireDate(makeBody(), "startDate") == expected);
}

DROGON_TEST(JsonFieldsRejectsInvalidDate) {
    CHECK_THROWS_AS((void)tripsplit::api::requireDate(makeBody(), "badDate"), ValidationError);
    CHECK_THROWS_AS((void)tripsplit::api::requireDate(makeBody(), "name"), ValidationError);
    CHECK_THROWS_AS((void)tripsplit::api::requireDate(makeBody(), "count"), ValidationError);
}
