#include "api/json/JsonFields.h"

#include <chrono>
#include <optional>
#include <string>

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
    json["nickname"] = Json::Value(); // null
    json["amountCents"] = Json::Int64{1'000'000'000'000};
    json["half"] = 12.5;
    json["occurredAt"] = "2027-01-10T08:30:00Z";
    json["shares"] = Json::Value(Json::arrayValue);
    json["shares"].append("one");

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

// optionalString

DROGON_TEST(JsonFieldsReadsOptionalString) {
    CHECK(tripsplit::api::optionalString(makeBody(), "name") == std::optional<std::string>("Beach trip"));
}

DROGON_TEST(JsonFieldsTreatsMissingOrNullOptionalStringAsNone) {
    CHECK(!tripsplit::api::optionalString(makeBody(), "missing").has_value());
    CHECK(!tripsplit::api::optionalString(makeBody(), "nickname").has_value());
}

DROGON_TEST(JsonFieldsRejectsNonStringOptionalString) {
    CHECK_THROWS_AS((void)tripsplit::api::optionalString(makeBody(), "count"), ValidationError);
}

// requireInt64

DROGON_TEST(JsonFieldsReadsInt64) {
    CHECK(tripsplit::api::requireInt64(makeBody(), "count") == 3);
    CHECK(tripsplit::api::requireInt64(makeBody(), "amountCents") == 1'000'000'000'000);
}

DROGON_TEST(JsonFieldsRejectsMissingOrNonIntegerField) {
    CHECK_THROWS_AS((void)tripsplit::api::requireInt64(makeBody(), "missing"), ValidationError);
    CHECK_THROWS_AS((void)tripsplit::api::requireInt64(makeBody(), "half"), ValidationError);
    CHECK_THROWS_AS((void)tripsplit::api::requireInt64(makeBody(), "name"), ValidationError);
}

// requireTimestamp

DROGON_TEST(JsonFieldsReadsTimestamp) {
    using namespace std::chrono;
    const sys_seconds expected = sys_days{year{2027} / January / day{10}} + hours{8} + minutes{30};

    CHECK(tripsplit::api::requireTimestamp(makeBody(), "occurredAt") == expected);
}

DROGON_TEST(JsonFieldsRejectsInvalidTimestamp) {
    CHECK_THROWS_AS((void)tripsplit::api::requireTimestamp(makeBody(), "startDate"), ValidationError);
    CHECK_THROWS_AS((void)tripsplit::api::requireTimestamp(makeBody(), "missing"), ValidationError);
}

// requireArray

DROGON_TEST(JsonFieldsReadsArray) {
    const auto body = makeBody(); // requireArray returns a reference into it
    const auto& shares = tripsplit::api::requireArray(body, "shares");

    CHECK(shares.size() == 1);
}

DROGON_TEST(JsonFieldsRejectsMissingOrNonArrayField) {
    CHECK_THROWS_AS((void)tripsplit::api::requireArray(makeBody(), "missing"), ValidationError);
    CHECK_THROWS_AS((void)tripsplit::api::requireArray(makeBody(), "name"), ValidationError);
}
