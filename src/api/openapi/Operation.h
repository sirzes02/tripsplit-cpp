#pragma once

#include <concepts>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#include <drogon/HttpTypes.h>
#include <json/value.h>

#include "api/openapi/Schema.h"

namespace tripsplit::api::openapi {

// One route of the API as OpenAPI describes it. Each controller lists its routes in documentation(), next to its
// METHOD_LIST; the server refuses to start when a route and its Operation do not match (OpenApiDocument.h).
//   Operation::get("getTrip", "/api/v1/trips/{tripId}", "Get a trip")
//       .returns<TripDto>(drogon::k200OK, "The trip")
//       .versioned()
//       .fails({drogon::k404NotFound})
// Path parameters ({tripId}) are documented from the path. Every operation can also fail with a 500. The DTOs an
// operation names bring their schemas into components/schemas, so no list of DTOs is kept anywhere else.
class Operation {
public:
    // id: the operationId, a unique camelCase name that client generators turn into a function name
    [[nodiscard]] static Operation get(const std::string& id, const std::string& path, const std::string& summary);
    [[nodiscard]] static Operation post(const std::string& id, const std::string& path, const std::string& summary);
    [[nodiscard]] static Operation put(const std::string& id, const std::string& path, const std::string& summary);
    [[nodiscard]] static Operation del(const std::string& id, const std::string& path, const std::string& summary);

    Operation& describe(const std::string& description);
    // A required JSON request body read by Dto::fromJson (Dto::inputSchema()). Adds the 400 and 413 responses.
    template <DocumentedInputDto Dto> Operation& body() {
        return jsonBody(useSchema(std::string(Dto::kSchemaName) + "Input", Dto::inputSchema()));
    }
    // A response written by Dto::toJson (Dto::schema())
    template <DocumentedDto Dto> Operation& returns(drogon::HttpStatusCode status, const std::string& description) {
        return returns(status, description, useSchema(Dto::kSchemaName, Dto::schema()));
    }
    // A response described here, for bodies that have no DTO of their own (health checks, HTML)
    Operation& returns(drogon::HttpStatusCode status, const std::string& description, const Schema& schema,
                       const std::string& mediaType = "application/json");
    // 200 with one page of a list (api::PageJson): { "<itemsKey>": [Dto...], "nextCursor": ... }, and the limit and
    // cursor query parameters. Adds 400.
    template <DocumentedDto Dto> Operation& returnsPage(const std::string& itemsKey, const std::string& description) {
        return page(itemsKey, useSchema(Dto::kSchemaName, Dto::schema()), description);
    }
    // A query parameter besides limit and cursor, such as ?currency=COP. Invalid values are a 400.
    Operation& query(const std::string& name, const std::string& description, const Schema& schema,
                     Schema::Presence presence = Schema::Presence::Optional);
    // 204 without a body
    Operation& returnsNothing(const std::string& description);
    // Error responses the route can give besides 500 (components/responses, by status)
    Operation& fails(std::initializer_list<drogon::HttpStatusCode> statuses);
    // The success response has an ETag with the version (api::makeVersionedResponse)
    Operation& versioned();
    // Takes an optional If-Match header with the expected version (api::ETag::expectedVersion). Adds 400 and 412.
    Operation& conditional();
    // Takes an optional Idempotency-Key header (api::IdempotentRequests). Adds 400, 409 and 422.
    Operation& idempotent();

    [[nodiscard]] drogon::HttpMethod method() const { return method_; }
    [[nodiscard]] const std::string& path() const { return path_; }
    // The schemas of the DTOs it names, for components/schemas
    [[nodiscard]] const std::vector<std::pair<std::string, Schema>>& schemas() const { return schemas_; }
    // The OpenAPI operation object
    [[nodiscard]] Json::Value json() const;

private:
    Operation(drogon::HttpMethod method, const std::string& id, std::string path, const std::string& summary);

    void addParameter(const std::string& componentName);
    // Keeps schema for components/schemas and returns the $ref to it
    Schema useSchema(const std::string& name, const Schema& schema);
    Operation& jsonBody(const Schema& schema);
    Operation& page(const std::string& itemsKey, const Schema& item, const std::string& description);

    drogon::HttpMethod method_;
    std::string path_;
    Json::Value json_;
    std::vector<std::pair<std::string, Schema>> schemas_;
    bool versioned_ = false;
    bool idempotent_ = false;
};

// The routes of one controller, shown together under one tag
struct Tag {
    std::string name;
    std::string description;
    std::vector<Operation> operations;
};

// A controller that documents its routes: a static documentation() next to its METHOD_LIST.
// app::ApiControllers only registers controllers that do.
template <typename Controller>
concept DocumentedController = requires {
    { Controller::documentation() } -> std::same_as<Tag>;
};

} // namespace tripsplit::api::openapi
