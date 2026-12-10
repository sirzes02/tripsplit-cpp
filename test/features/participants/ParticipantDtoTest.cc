#include "features/participants/api/dto/ParticipantDto.h"

#include <optional>

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/errors/ValidationError.h"
#include "support/ParticipantTestData.h"
#include "support/SchemaCheck.h"

namespace {

using tripsplit::participants::ParticipantDto;
using tripsplit::participants::testdata::makeParticipant;
using tripsplit::shared::ValidationError;
using tripsplit::testsupport::inputSchemaProblems;
using tripsplit::testsupport::noProblems;
using tripsplit::testsupport::schemaProblems;

// A body with every field fromJson reads
Json::Value participantJson() {
    Json::Value json;
    json["name"] = "Ana";
    json["email"] = "ana@example.com";

    return json;
}

} // namespace

DROGON_TEST(ParticipantDtoFromJsonReadsFields) {
    Json::Value json;
    json["name"] = "Ana";
    json["email"] = "ana@example.com";

    const auto newParticipant = ParticipantDto::fromJson(json);

    CHECK(newParticipant.name == "Ana");
    CHECK(newParticipant.email == "ana@example.com");
}

DROGON_TEST(ParticipantDtoFromJsonAcceptsMissingOrNullEmail) {
    Json::Value json;
    json["name"] = "Ana";
    CHECK(!ParticipantDto::fromJson(json).email.has_value());

    json["email"] = Json::Value(Json::nullValue);
    CHECK(!ParticipantDto::fromJson(json).email.has_value());
}

DROGON_TEST(ParticipantDtoFromJsonRejectsNonObject) {
    CHECK_THROWS_AS((void)ParticipantDto::fromJson(Json::Value(Json::arrayValue)), ValidationError);
}

DROGON_TEST(ParticipantDtoFromJsonRejectsMissingName) {
    Json::Value json;
    json["email"] = "ana@example.com";

    CHECK_THROWS_AS((void)ParticipantDto::fromJson(json), ValidationError);
}

DROGON_TEST(ParticipantDtoFromJsonRejectsNonStringEmail) {
    Json::Value json;
    json["name"] = "Ana";
    json["email"] = 42;

    CHECK_THROWS_AS((void)ParticipantDto::fromJson(json), ValidationError);
}

DROGON_TEST(ParticipantDtoToJsonWritesAllFields) {
    const auto json = ParticipantDto::toJson(makeParticipant("participant-1"));

    CHECK(json["id"].asString() == "participant-1");
    CHECK(json["tripId"].asString() == "trip-1");
    CHECK(json["name"].asString() == "Ana");
    CHECK(json["email"].asString() == "ana@example.com");
    CHECK(json["createdAt"].isString());
    CHECK(json["updatedAt"].isString());
    CHECK(json["version"].asInt64() == 1);
}

DROGON_TEST(ParticipantDtoToJsonWritesNullEmail) {
    const auto json = ParticipantDto::toJson(makeParticipant("participant-1", std::nullopt));

    CHECK(json.isMember("email"));
    CHECK(json["email"].isNull());
}

// OpenAPI schemas (docs/openapi.json)

DROGON_TEST(ParticipantDtoToJsonFitsItsSchema) {
    CHECK(noProblems(
        schemaProblems(ParticipantDto::schema().json(), ParticipantDto::toJson(makeParticipant("participant-1")))));
    CHECK(noProblems(schemaProblems(ParticipantDto::schema().json(),
                                    ParticipantDto::toJson(makeParticipant("participant-1", std::nullopt)))));
}

DROGON_TEST(ParticipantDtoInputSchemaMatchesFromJson) {
    CHECK(noProblems(inputSchemaProblems(ParticipantDto::inputSchema().json(), participantJson(),
                                         [](const Json::Value& json) { return ParticipantDto::fromJson(json); })));
}
