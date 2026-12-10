#include "features/trips/api/dto/TripDto.h"

#include <chrono>
#include <string>

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/errors/ValidationError.h"
#include "shared/json/JsonText.h"
#include "support/SchemaCheck.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::ValidationError;
using tripsplit::testsupport::inputSchemaProblems;
using tripsplit::testsupport::noProblems;
using tripsplit::testsupport::schemaProblems;
using tripsplit::trips::TripDto;
using tripsplit::trips::testdata::date;
using tripsplit::trips::testdata::makeTrip;

// The JSON value of the text (null if it is not valid JSON).
Json::Value parseJson(const std::string& text) {
    return tripsplit::shared::parseJson(text).value_or(Json::Value());
}

// The message of the ValidationError thrown by fromJson, or "" if it does not throw.
std::string fromJsonError(const std::string& body) {
    try {
        (void)TripDto::fromJson(parseJson(body));
    } catch (const ValidationError& error) {
        return error.what();
    }

    return "";
}

} // namespace

// fromJson

DROGON_TEST(TripDtoFromJsonReadsAllFields) {
    const auto newTrip = TripDto::fromJson(parseJson(
        R"({ "name": "Beach trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" })"));

    CHECK(newTrip.name == "Beach trip");
    CHECK(newTrip.destination == "Cartagena");
    CHECK(newTrip.startDate == date(2027, 1, 10));
    CHECK(newTrip.endDate == date(2027, 1, 15));
}

DROGON_TEST(TripDtoFromJsonIgnoresUnknownFields) {
    const auto error = fromJsonError(
        R"({ "name": "Beach trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15",
             "id": "client-id", "createdAt": "2020-01-01T00:00:00Z" })");

    CHECK(error.empty());
}

DROGON_TEST(TripDtoFromJsonRejectsMissingField) {
    const auto error = fromJsonError(R"({ "name": "Beach trip", "startDate": "2027-01-10", "endDate": "2027-01-15" })");

    CHECK(error == "destination must be a string");
}

DROGON_TEST(TripDtoFromJsonRejectsWrongType) {
    const auto error = fromJsonError(
        R"({ "name": 42, "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" })");

    CHECK(error == "name must be a string");
}

DROGON_TEST(TripDtoFromJsonRejectsInvalidDate) {
    const auto error = fromJsonError(
        R"({ "name": "Beach trip", "destination": "Cartagena", "startDate": "2027-02-30", "endDate": "2027-03-01" })");

    CHECK(error == "startDate must be a date (YYYY-MM-DD)");
}

DROGON_TEST(TripDtoFromJsonRejectsBodyThatIsNotAnObject) {
    CHECK(fromJsonError("[]") == "body must be a JSON object");
    CHECK(fromJsonError(R"("Beach trip")") == "body must be a JSON object");
}

// toJson

DROGON_TEST(TripDtoToJsonWritesAllFields) {
    auto trip = makeTrip("trip-1");
    trip.createdAt = std::chrono::sys_days{date(2026, 12, 8)} + std::chrono::hours{7} + std::chrono::minutes{1} +
                     std::chrono::seconds{55};

    trip.updatedAt = trip.createdAt + std::chrono::hours{1};
    trip.version = 3;

    const auto json = TripDto::toJson(trip);

    CHECK(json.getMemberNames().size() == 8);
    CHECK(json["id"].asString() == "trip-1");
    CHECK(json["name"].asString() == "Cartagena");
    CHECK(json["destination"].asString() == "Colombia");
    CHECK(json["startDate"].asString() == "2027-01-10");
    CHECK(json["endDate"].asString() == "2027-01-15");
    CHECK(json["createdAt"].asString() == "2026-12-08T07:01:55Z");
    CHECK(json["updatedAt"].asString() == "2026-12-08T08:01:55Z");
    CHECK(json["version"].asInt64() == 3);
}

// OpenAPI schemas (docs/openapi.json)

DROGON_TEST(TripDtoToJsonFitsItsSchema) {
    CHECK(noProblems(schemaProblems(TripDto::schema().json(), TripDto::toJson(makeTrip("trip-1")))));
}

DROGON_TEST(TripDtoInputSchemaMatchesFromJson) {
    CHECK(noProblems(inputSchemaProblems(
        TripDto::inputSchema().json(),
        parseJson(R"({"name": "Japan", "destination": "Tokyo", "startDate": "2027-04-01", "endDate": "2027-04-10"})"),
        [](const Json::Value& json) { return TripDto::fromJson(json); })));
}
