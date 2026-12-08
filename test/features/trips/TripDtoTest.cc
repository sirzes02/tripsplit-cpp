#include "features/trips/api/dto/TripDto.h"

#include <chrono>
#include <sstream>
#include <string>
#include <vector>

#include <drogon/drogon_test.h>
#include <json/reader.h>
#include <json/value.h>

#include "shared/errors/ValidationError.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::ValidationError;
using tripsplit::trips::Trip;
using tripsplit::trips::TripDto;
using tripsplit::trips::testdata::date;
using tripsplit::trips::testdata::makeTrip;

Json::Value parseJson(const std::string& text) {
    const Json::CharReaderBuilder builder;
    std::istringstream stream(text);
    Json::Value value;
    std::string errors;
    Json::parseFromStream(builder, stream, &value, &errors);

    return value;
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
    CHECK(fromJsonError("[]") == "Body must be a JSON object");
    CHECK(fromJsonError(R"("Beach trip")") == "Body must be a JSON object");
}

// toJson

DROGON_TEST(TripDtoToJsonWritesAllFields) {
    auto trip = makeTrip("trip-1");
    trip.createdAt = std::chrono::sys_days{date(2026, 12, 8)} + std::chrono::hours{7} + std::chrono::minutes{1} +
                     std::chrono::seconds{55};

    const auto json = TripDto::toJson(trip);

    CHECK(json.getMemberNames().size() == 6);
    CHECK(json["id"].asString() == "trip-1");
    CHECK(json["name"].asString() == "Cartagena");
    CHECK(json["destination"].asString() == "Colombia");
    CHECK(json["startDate"].asString() == "2027-01-10");
    CHECK(json["endDate"].asString() == "2027-01-15");
    CHECK(json["createdAt"].asString() == "2026-12-08T07:01:55Z");
}

DROGON_TEST(TripDtoToJsonWrapsListInTrips) {
    const std::vector<Trip> trips{makeTrip("trip-1"), makeTrip("trip-2")};

    const auto json = TripDto::toJson(trips);

    REQUIRE(json["trips"].isArray());
    CHECK(json["trips"].size() == 2);
    CHECK(json["trips"][Json::ArrayIndex{1}]["id"].asString() == "trip-2");
}

DROGON_TEST(TripDtoToJsonWritesEmptyListAsArray) {
    const auto json = TripDto::toJson(std::vector<Trip>{});

    // An empty array, not null: clients can always iterate "trips"
    CHECK(json["trips"].isArray());
    CHECK(json["trips"].empty());
}
