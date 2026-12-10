#include "features/settlements/api/dto/SettlementDto.h"

#include <optional>

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/errors/ValidationError.h"
#include "support/SchemaCheck.h"
#include "support/SettlementTestData.h"

namespace {

using tripsplit::settlements::SettlementDto;
using tripsplit::settlements::testdata::kAnaId;
using tripsplit::settlements::testdata::kLuisId;
using tripsplit::settlements::testdata::kPaidAt;
using tripsplit::settlements::testdata::makeSettlement;
using tripsplit::shared::ValidationError;
using tripsplit::testsupport::inputSchemaProblems;
using tripsplit::testsupport::noProblems;
using tripsplit::testsupport::schemaProblems;

// A valid body: Luis paid Ana 50.00 COP
Json::Value makeJson() {
    Json::Value json;
    json["fromParticipantId"] = kLuisId;
    json["toParticipantId"] = kAnaId;
    json["amountCents"] = 5000;
    json["currencyCode"] = "COP";
    json["paidAt"] = "2027-01-12T18:00:00Z";
    json["note"] = "Dinner";

    return json;
}

} // namespace

// fromJson

DROGON_TEST(SettlementDtoFromJsonReadsFields) {
    const auto settlement = SettlementDto::fromJson(makeJson());

    CHECK(settlement.fromParticipantId == kLuisId);
    CHECK(settlement.toParticipantId == kAnaId);
    CHECK(settlement.amountCents == 5000);
    CHECK(settlement.currencyCode == "COP");
    CHECK(settlement.paidAt == kPaidAt);
    CHECK(settlement.note == "Dinner");
}

DROGON_TEST(SettlementDtoFromJsonReadsMissingOrNullNoteAsNoNote) {
    auto json = makeJson();
    json.removeMember("note");
    CHECK(!SettlementDto::fromJson(json).note.has_value());

    json["note"] = Json::Value(Json::nullValue);
    CHECK(!SettlementDto::fromJson(json).note.has_value());
}

DROGON_TEST(SettlementDtoFromJsonReadsAmountsBeyond32Bits) {
    auto json = makeJson();
    json["amountCents"] = Json::Int64{1'000'000'000'000};

    CHECK(SettlementDto::fromJson(json).amountCents == 1'000'000'000'000);
}

DROGON_TEST(SettlementDtoFromJsonRejectsNonObject) {
    CHECK_THROWS_AS((void)SettlementDto::fromJson(Json::Value(Json::arrayValue)), ValidationError);
}

DROGON_TEST(SettlementDtoFromJsonRejectsMissingFields) {
    for (const char* field : {"fromParticipantId", "toParticipantId", "amountCents", "currencyCode", "paidAt"}) {
        auto json = makeJson();
        json.removeMember(field);

        CHECK_THROWS_AS((void)SettlementDto::fromJson(json), ValidationError);
    }
}

DROGON_TEST(SettlementDtoFromJsonRejectsWrongTypes) {
    auto json = makeJson();
    json["amountCents"] = 10.5;
    CHECK_THROWS_AS((void)SettlementDto::fromJson(json), ValidationError);

    json = makeJson();
    json["note"] = 42;
    CHECK_THROWS_AS((void)SettlementDto::fromJson(json), ValidationError);

    json = makeJson();
    json["paidAt"] = "2027-01-12";
    CHECK_THROWS_AS((void)SettlementDto::fromJson(json), ValidationError);
}

// toJson

DROGON_TEST(SettlementDtoToJsonWritesAllFields) {
    const auto json = SettlementDto::toJson(makeSettlement("settlement-1"));

    CHECK(json["id"].asString() == "settlement-1");
    CHECK(json["tripId"].asString() == "trip-1");
    CHECK(json["fromParticipantId"].asString() == kLuisId);
    CHECK(json["toParticipantId"].asString() == kAnaId);
    CHECK(json["amountCents"].asInt64() == 5000);
    CHECK(json["currencyCode"].asString() == "COP");
    CHECK(json["paidAt"].asString() == "2027-01-12T18:00:00Z");
    CHECK(json["note"].asString() == "Dinner");
    CHECK(json["createdAt"].isString());
    CHECK(json["updatedAt"].isString());
    CHECK(json["version"].asInt64() == 1);
}

DROGON_TEST(SettlementDtoToJsonWritesMissingNoteAsNull) {
    auto settlement = makeSettlement("settlement-1");
    settlement.note.reset();

    const auto json = SettlementDto::toJson(settlement);

    CHECK(json.isMember("note"));
    CHECK(json["note"].isNull());
}

// OpenAPI schemas (docs/openapi.json)

DROGON_TEST(SettlementDtoToJsonFitsItsSchema) {
    auto settlement = makeSettlement("settlement-1");
    CHECK(noProblems(schemaProblems(SettlementDto::schema().json(), SettlementDto::toJson(settlement))));

    settlement.note = std::nullopt;
    CHECK(noProblems(schemaProblems(SettlementDto::schema().json(), SettlementDto::toJson(settlement))));
}

DROGON_TEST(SettlementDtoInputSchemaMatchesFromJson) {
    CHECK(noProblems(inputSchemaProblems(SettlementDto::inputSchema().json(), makeJson(),
                                         [](const Json::Value& json) { return SettlementDto::fromJson(json); })));
}
