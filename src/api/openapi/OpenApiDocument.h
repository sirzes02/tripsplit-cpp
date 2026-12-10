#pragma once

#include <string>
#include <vector>

#include <drogon/HttpTypes.h>
#include <json/value.h>

#include "api/openapi/Operation.h"

namespace tripsplit::api::openapi {

// What the OpenAPI document is built from: the tags, one per controller with its operations (app::ApiControllers
// collects them). The schemas of the bodies come from the DTOs the operations name.
struct ApiDescription {
    std::string title;
    std::string version;
    std::string description;
    std::vector<Tag> tags;
};

// The OpenAPI 3.1 document. Besides the schemas of the operations' DTOs it defines the shared pieces operations refer
// to: the Error body, the error responses by status, the limit, cursor, If-Match and Idempotency-Key parameters and the
// ETag, X-Request-Id and Idempotent-Replayed headers.
[[nodiscard]] Json::Value buildDocument(const ApiDescription& api);

// A route as Drogon registered it (drogon::app().getHandlersInfo())
struct Route {
    drogon::HttpMethod method;
    std::string path;
};

// What makes the document wrong, one message each: a route without an Operation, an Operation without a route,
// operationIds used twice and two different schemas with the same name. Empty when the document matches the routes.
[[nodiscard]] std::vector<std::string> findMismatches(const std::vector<Route>& routes, const std::vector<Tag>& tags);

// Every "#/components/<section>/<name>" the document refers to without defining it, as "<section>/<name>", such as
// "responses/401" after fails({drogon::k401Unauthorized}) while no 401 response is defined
[[nodiscard]] std::vector<std::string> unresolvedReferences(const Json::Value& document);

} // namespace tripsplit::api::openapi
