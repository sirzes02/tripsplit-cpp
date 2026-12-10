#include "app/ApiControllers.h"

#include "api/openapi/OpenApiDocument.h"
#include "app/BuildInfo.h"
#include "features/docs/api/controllers/DocsController.h"

namespace tripsplit::app {

namespace {

constexpr auto kTitle = "TripSplit API";
constexpr auto kDescription = "Split the expenses of a trip between its participants. Conventions (pagination, ETag "
                              "and If-Match, Idempotency-Key, errors, money in cents) are explained in the README. "
                              "This document is generated from the code: do not edit docs/openapi.json by hand "
                              "(docs/adr/0014).";

// The routes Drogon registered, to check the OpenAPI document against
std::vector<api::openapi::Route> registeredRoutes() {
    std::vector<api::openapi::Route> routes;

    for (const auto& [path, method, handler] : drogon::app().getHandlersInfo()) {
        routes.push_back({.method = method, .path = path});
    }

    return routes;
}

} // namespace

std::vector<std::string> ApiControllers::addDocs() {
    tags_.push_back(docs::DocsController::documentation());

    const auto document =
        api::openapi::buildDocument({.title = kTitle, .version = kVersion, .description = kDescription, .tags = tags_});
    drogon::app().registerController(std::make_shared<docs::DocsController>(document));

    auto problems = api::openapi::findMismatches(registeredRoutes(), tags_);
    for (const auto& reference : api::openapi::unresolvedReferences(document)) {
        problems.push_back(reference + " is referred to but not defined: add it to OpenApiDocument.cc");
    }

    return problems;
}

} // namespace tripsplit::app
