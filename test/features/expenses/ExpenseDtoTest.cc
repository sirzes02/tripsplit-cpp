#include "features/expenses/api/dto/ExpenseDto.h"

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/errors/ValidationError.h"
#include "support/ExpenseTestData.h"
#include "support/SchemaCheck.h"

namespace {

using tripsplit::expenses::ExpenseDto;
using tripsplit::expenses::testdata::kAnaId;
using tripsplit::expenses::testdata::kLuisId;
using tripsplit::expenses::testdata::kOccurredAt;
using tripsplit::expenses::testdata::makeExpense;
using tripsplit::shared::ValidationError;
using tripsplit::testsupport::inputSchemaProblems;
using tripsplit::testsupport::noProblems;
using tripsplit::testsupport::schemaProblems;

// A valid body: Ana paid 10.01 COP and owes all of it
Json::Value makeJson() {
    Json::Value share;
    share["participantId"] = kAnaId;
    share["shareBasisPoints"] = 10000;

    Json::Value json;
    json["description"] = "Dinner";
    json["amountCents"] = 1001;
    json["currencyCode"] = "COP";
    json["paidByParticipantId"] = kAnaId;
    json["occurredAt"] = "2027-01-11T20:00:00Z";
    json["shares"].append(share);

    return json;
}

} // namespace

// fromJson

DROGON_TEST(ExpenseDtoFromJsonReadsFields) {
    const auto expense = ExpenseDto::fromJson(makeJson());

    CHECK(expense.description == "Dinner");
    CHECK(expense.amountCents == 1001);
    CHECK(expense.currencyCode == "COP");
    CHECK(expense.paidByParticipantId == kAnaId);
    CHECK(expense.occurredAt == kOccurredAt);
    REQUIRE(expense.shares.size() == 1);
    CHECK(expense.shares[0].participantId == kAnaId);
    CHECK(expense.shares[0].shareBasisPoints == 10000);
}

DROGON_TEST(ExpenseDtoFromJsonReadsAmountsBeyond32Bits) {
    auto json = makeJson();
    json["amountCents"] = Json::Int64{1'000'000'000'000};

    CHECK(ExpenseDto::fromJson(json).amountCents == 1'000'000'000'000);
}

DROGON_TEST(ExpenseDtoFromJsonIgnoresAmountOwedFromClient) {
    auto json = makeJson();
    json["shares"][0]["amountOwedCents"] = 999;

    CHECK(ExpenseDto::fromJson(json).shares[0].amountOwedCents == 0);
}

DROGON_TEST(ExpenseDtoFromJsonRejectsNonObject) {
    CHECK_THROWS_AS((void)ExpenseDto::fromJson(Json::Value(Json::arrayValue)), ValidationError);
}

DROGON_TEST(ExpenseDtoFromJsonRejectsMissingFields) {
    for (const char* field :
         {"description", "amountCents", "currencyCode", "paidByParticipantId", "occurredAt", "shares"}) {
        auto json = makeJson();
        json.removeMember(field);

        CHECK_THROWS_AS((void)ExpenseDto::fromJson(json), ValidationError);
    }
}

DROGON_TEST(ExpenseDtoFromJsonRejectsNonIntegerAmounts) {
    auto json = makeJson();
    json["amountCents"] = 10.5;
    CHECK_THROWS_AS((void)ExpenseDto::fromJson(json), ValidationError);

    json["amountCents"] = "1001";
    CHECK_THROWS_AS((void)ExpenseDto::fromJson(json), ValidationError);

    json = makeJson();
    json["shares"][0]["shareBasisPoints"] = "10000";
    CHECK_THROWS_AS((void)ExpenseDto::fromJson(json), ValidationError);
}

DROGON_TEST(ExpenseDtoFromJsonRejectsInvalidOccurredAt) {
    for (const char* occurredAt : {"2027-01-11", "2027-01-11 20:00:00", "yesterday"}) {
        auto json = makeJson();
        json["occurredAt"] = occurredAt;

        CHECK_THROWS_AS((void)ExpenseDto::fromJson(json), ValidationError);
    }
}

DROGON_TEST(ExpenseDtoFromJsonRejectsSharesThatAreNotAnArrayOfObjects) {
    auto json = makeJson();
    json["shares"] = "everyone";
    CHECK_THROWS_AS((void)ExpenseDto::fromJson(json), ValidationError);

    json["shares"] = Json::Value(Json::arrayValue);
    json["shares"].append(kAnaId);
    CHECK_THROWS_AS((void)ExpenseDto::fromJson(json), ValidationError);
}

// toJson

DROGON_TEST(ExpenseDtoToJsonWritesAllFields) {
    const auto json = ExpenseDto::toJson(makeExpense("expense-1"));

    CHECK(json["id"].asString() == "expense-1");
    CHECK(json["tripId"].asString() == "trip-1");
    CHECK(json["description"].asString() == "Dinner");
    CHECK(json["amountCents"].asInt64() == 1001);
    CHECK(json["currencyCode"].asString() == "COP");
    CHECK(json["paidByParticipantId"].asString() == kAnaId);
    CHECK(json["occurredAt"].asString() == "2027-01-11T20:00:00Z");
    CHECK(json["createdAt"].isString());
    CHECK(json["updatedAt"].isString());
    CHECK(json["version"].asInt64() == 1);
}

DROGON_TEST(ExpenseDtoToJsonWritesSharesInOrder) {
    const auto shares = ExpenseDto::toJson(makeExpense("expense-1"))["shares"];

    REQUIRE(shares.isArray());
    REQUIRE(shares.size() == 2);
    CHECK(shares[0]["participantId"].asString() == kAnaId);
    CHECK(shares[0]["shareBasisPoints"].asInt64() == 5000);
    CHECK(shares[0]["amountOwedCents"].asInt64() == 501);
    CHECK(shares[1]["participantId"].asString() == kLuisId);
    CHECK(shares[1]["amountOwedCents"].asInt64() == 500);
}

// OpenAPI schemas (docs/openapi.json)

DROGON_TEST(ExpenseDtoToJsonFitsItsSchema) {
    CHECK(noProblems(schemaProblems(ExpenseDto::schema().json(), ExpenseDto::toJson(makeExpense("expense-1")))));
}

DROGON_TEST(ExpenseDtoInputSchemaMatchesFromJson) {
    CHECK(noProblems(inputSchemaProblems(ExpenseDto::inputSchema().json(), makeJson(),
                                         [](const Json::Value& json) { return ExpenseDto::fromJson(json); })));
}
