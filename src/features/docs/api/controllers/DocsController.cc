#include "features/docs/api/controllers/DocsController.h"

#include "api/openapi/Schema.h"
#include "shared/json/JsonText.h"

namespace tripsplit::docs {

namespace {

// Scalar's API reference (https://github.com/scalar/scalar), pinned to its major version
constexpr auto kPage = R"(<!doctype html>
<html lang="en">
  <head>
    <title>TripSplit API</title>
    <meta charset="utf-8" />
    <meta name="viewport" content="width=device-width, initial-scale=1" />
  </head>
  <body>
    <script id="api-reference" data-url="/openapi.json"></script>
    <script src="https://cdn.jsdelivr.net/npm/@scalar/api-reference@1"></script>
  </body>
</html>
)";

} // namespace

DocsController::DocsController(const Json::Value& document) : documentText_(shared::toPrettyJson(document)) {}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Drogon routes call member functions
drogon::Task<drogon::HttpResponsePtr> DocsController::openApi(drogon::HttpRequestPtr /*request*/) const {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    response->setBody(documentText_);

    co_return response;
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Drogon routes call member functions
drogon::Task<drogon::HttpResponsePtr> DocsController::page(drogon::HttpRequestPtr /*request*/) const {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setContentTypeCode(drogon::CT_TEXT_HTML);
    response->setBody(kPage);

    co_return response;
}

api::openapi::Tag DocsController::documentation() {
    using api::openapi::Operation;
    using api::openapi::Schema;

    return {
        .name = "Docs",
        .description = "This description of the API",
        .operations =
            {
                Operation::get("getOpenApiDocument", "/openapi.json", "OpenAPI document")
                    .describe("This document, OpenAPI 3.1. docs/openapi.json in the repository has the same content.")
                    .returns(drogon::k200OK, "The OpenAPI document", Schema::object("An OpenAPI 3.1 document")),
                Operation::get("getDocsPage", "/docs", "API reference page")
                    .describe("A page to browse this document and try the requests.")
                    .returns(drogon::k200OK, "An HTML page", Schema::string("HTML"), "text/html"),
            },
    };
}

} // namespace tripsplit::docs
