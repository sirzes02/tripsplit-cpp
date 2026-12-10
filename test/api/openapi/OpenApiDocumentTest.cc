#include "api/openapi/OpenApiDocument.h"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include <drogon/drogon_test.h>
#include <json/value.h>

namespace {

using tripsplit::api::openapi::ApiDescription;
using tripsplit::api::openapi::buildDocument;
using tripsplit::api::openapi::findMismatches;
using tripsplit::api::openapi::Operation;
using tripsplit::api::openapi::Route;
using tripsplit::api::openapi::Schema;
using tripsplit::api::openapi::Tag;
using tripsplit::api::openapi::unresolvedReferences;
using Presence = Schema::Presence;

struct ItemDto {
    static constexpr auto kSchemaName = "Item";
    static Schema schema() { return Schema::object("An item").property("id", Schema::string("Its id")); }
    static Schema inputSchema() { return Schema::object("A new item"); }
};

// Same name as ItemDto, different schema
struct OtherItemDto {
    static constexpr auto kSchemaName = "Item";
    static Schema schema() { return Schema::object("Another item"); }
};

static_assert(tripsplit::api::openapi::DocumentedInputDto<ItemDto>);
static_assert(!tripsplit::api::openapi::DocumentedInputDto<OtherItemDto>);
static_assert(tripsplit::api::openapi::DocumentedDto<OtherItemDto>);

Tag itemsTag() {
    return {
        .name = "Items",
        .description = "Items of a trip",
        .operations =
            {
                Operation::get("listItems", "/trips/{tripId}/items", "List items")
                    .returnsPage<ItemDto>("items", "Items, newest first"),
                Operation::put("updateItem", "/trips/{tripId}/items/{itemId}", "Replace an item")
                    .body<ItemDto>()
                    .returns<ItemDto>(drogon::k200OK, "The item")
                    .versioned()
                    .conditional()
                    .fails({drogon::k404NotFound}),
            },
    };
}

bool hasParameterRef(const Json::Value& operation, const std::string& name) {
    return std::ranges::any_of(operation["parameters"], [&name](const Json::Value& parameter) {
        return parameter["$ref"].asString() == "#/components/parameters/" + name;
    });
}

} // namespace

DROGON_TEST(OperationDocumentsPathParametersFromThePath) {
    const auto operation = itemsTag().operations[1].json();

    REQUIRE(operation["parameters"].size() >= 2);
    CHECK(operation["parameters"][0]["name"].asString() == "tripId");
    CHECK(operation["parameters"][0]["in"].asString() == "path");
    CHECK(operation["parameters"][0]["required"].asBool());
    CHECK(operation["parameters"][0]["description"].asString() == "Id of the trip");
    CHECK(operation["parameters"][1]["name"].asString() == "itemId");
}

DROGON_TEST(OperationPageHasPaginationParametersAndNullableCursor) {
    const auto operation = itemsTag().operations[0].json();
    const auto& schema = operation["responses"]["200"]["content"]["application/json"]["schema"];

    CHECK(hasParameterRef(operation, "limit"));
    CHECK(hasParameterRef(operation, "cursor"));
    CHECK(schema["properties"]["items"]["items"]["$ref"].asString() == "#/components/schemas/Item");
    CHECK(schema["properties"]["nextCursor"]["type"][1].asString() == "null");
    CHECK(operation["responses"].isMember("400"));
}

DROGON_TEST(OperationAddsTheResponsesAndHeadersItsOptionsImply) {
    const auto operation = itemsTag().operations[1].json();
    const auto& responses = operation["responses"];

    CHECK(hasParameterRef(operation, "If-Match"));
    CHECK(operation["requestBody"]["required"].asBool());
    for (const auto* status : {"400", "404", "412", "413", "500"}) {
        CHECK(responses[status]["$ref"].asString() == std::string("#/components/responses/") + status);
    }
    CHECK(responses["200"]["headers"].isMember("ETag"));
    CHECK(responses["200"]["headers"].isMember("X-Request-Id"));
    CHECK(!responses["200"]["headers"].isMember("Idempotent-Replayed"));
}

DROGON_TEST(OperationIdempotentTakesTheKeyAndMarksReplays) {
    const auto operation = Operation::post("createItem", "/items", "Create an item")
                               .returns<ItemDto>(drogon::k201Created, "The item")
                               .idempotent()
                               .json();

    CHECK(hasParameterRef(operation, "Idempotency-Key"));
    CHECK(operation["responses"]["201"]["headers"].isMember("Idempotent-Replayed"));
    CHECK(operation["responses"].isMember("409"));
    CHECK(operation["responses"].isMember("422"));
}

DROGON_TEST(BuildDocumentPutsOperationsUnderTheirPathAndMethod) {
    const auto document =
        buildDocument(ApiDescription{.title = "Test", .version = "1.2.3", .description = "", .tags = {itemsTag()}});

    CHECK(document["openapi"].asString() == "3.1.0");
    CHECK(document["info"]["version"].asString() == "1.2.3");
    CHECK(document["paths"]["/trips/{tripId}/items"]["get"]["operationId"].asString() == "listItems");
    CHECK(document["paths"]["/trips/{tripId}/items/{itemId}"]["put"]["tags"][0].asString() == "Items");
    CHECK(document["components"]["schemas"].isMember("Item"));
    CHECK(document["components"]["schemas"].isMember("Error"));
}

DROGON_TEST(FindMismatchesIsEmptyWhenRoutesAndOperationsMatch) {
    const std::vector<Route> routes{{.method = drogon::Get, .path = "/trips/{tripId}/items"},
                                    {.method = drogon::Put, .path = "/trips/{tripId}/items/{itemId}"}};

    CHECK(findMismatches(routes, {itemsTag()}).empty());
}

DROGON_TEST(FindMismatchesReportsUndocumentedRoutesAndOperationsWithoutRoute) {
    const std::vector<Route> routes{{.method = drogon::Get, .path = "/trips/{tripId}/items"},
                                    {.method = drogon::Delete, .path = "/trips/{tripId}/items/{itemId}"}};

    const auto mismatches = findMismatches(routes, {itemsTag()});

    REQUIRE(mismatches.size() == 2);
    CHECK(mismatches[0].starts_with("PUT /trips/{tripId}/items/{itemId} is documented but has no route"));
    CHECK(mismatches[1].starts_with("DELETE /trips/{tripId}/items/{itemId} has no OpenAPI operation"));
}

DROGON_TEST(FindMismatchesReportsRepeatedOperationIds) {
    Tag tag = itemsTag();
    tag.operations.push_back(Operation::get("listItems", "/other", "Same id"));
    const std::vector<Route> routes{{.method = drogon::Get, .path = "/trips/{tripId}/items"},
                                    {.method = drogon::Put, .path = "/trips/{tripId}/items/{itemId}"},
                                    {.method = drogon::Get, .path = "/other"}};

    const auto mismatches = findMismatches(routes, {tag});

    REQUIRE(mismatches.size() == 1);
    CHECK(mismatches[0] == "operationId listItems is used twice");
}

DROGON_TEST(OperationQueryAddsAParameterAndA400) {
    const auto operation = Operation::get("listItems", "/items", "List items")
                               .query("currency", "Only in this currency", Schema::string("").pattern("^[A-Z]{3}$"))
                               .query("all", "Include archived ones", Schema::boolean(""), Presence::Required)
                               .json();

    REQUIRE(operation["parameters"].size() == 2);
    CHECK(operation["parameters"][0]["name"].asString() == "currency");
    CHECK(operation["parameters"][0]["in"].asString() == "query");
    CHECK(!operation["parameters"][0]["required"].asBool());
    CHECK(operation["parameters"][0]["schema"]["pattern"].asString() == "^[A-Z]{3}$");
    CHECK(operation["parameters"][1]["required"].asBool());
    CHECK(operation["responses"].isMember("400"));
}

DROGON_TEST(SchemaDescribesBooleansNumbersAndMaps) {
    CHECK(Schema::boolean("Archived").json()["type"].asString() == "boolean");
    CHECK(Schema::number("Rate").json()["type"].asString() == "number");

    const auto totals = Schema::map(Schema::integer("Cents"), "Totals by currency").json();
    CHECK(totals["type"].asString() == "object");
    CHECK(totals["additionalProperties"]["type"].asString() == "integer");
}

DROGON_TEST(BuildDocumentTakesTheSchemasOfTheDtosItsOperationsName) {
    const auto document = buildDocument({.title = "Test", .version = "1", .description = "", .tags = {itemsTag()}});
    const auto& schemas = document["components"]["schemas"];

    CHECK(schemas["Item"] == ItemDto::schema().json());
    CHECK(schemas["ItemInput"] == ItemDto::inputSchema().json());
    CHECK(unresolvedReferences(document).empty());
}

DROGON_TEST(FindMismatchesReportsTwoSchemasWithTheSameName) {
    Tag tag = itemsTag();
    tag.operations.push_back(Operation::get("getOther", "/other", "Other").returns<OtherItemDto>(drogon::k200OK, ""));
    const std::vector<Route> routes{{.method = drogon::Get, .path = "/trips/{tripId}/items"},
                                    {.method = drogon::Put, .path = "/trips/{tripId}/items/{itemId}"},
                                    {.method = drogon::Get, .path = "/other"}};

    const auto mismatches = findMismatches(routes, {tag});

    REQUIRE(mismatches.size() == 1);
    CHECK(mismatches[0] == "two different schemas are named Item: rename one kSchemaName");
}

DROGON_TEST(UnresolvedReferencesListsWhatTheDocumentDoesNotDefine) {
    Tag tag = itemsTag();
    tag.operations.push_back(Operation::get("getSecret", "/secret", "Secret").fails({drogon::k401Unauthorized}));

    const auto document = buildDocument({.title = "Test", .version = "1", .description = "", .tags = {tag}});

    CHECK(unresolvedReferences(document) == std::vector<std::string>{"responses/401"});
}
