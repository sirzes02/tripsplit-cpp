#pragma once

#include <string>

#include <drogon/HttpController.h>
#include <json/value.h>

#include "api/openapi/Operation.h"

namespace tripsplit::docs {

// Publishes the API description: the OpenAPI document (docs/adr/0014) and a page to browse it. Like /health, its routes
// are not under /api/v1.
class DocsController : public drogon::HttpController<DocsController, false> {
public:
    // document: built by app::ApiControllers::addDocs() from every controller's documentation()
    explicit DocsController(const Json::Value& document);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(DocsController::openApi, "/openapi.json", drogon::Get);
    ADD_METHOD_TO(DocsController::page, "/docs", drogon::Get);
    METHOD_LIST_END

    // The OpenAPI description of the routes above (docs/openapi.json); keep it next to METHOD_LIST
    [[nodiscard]] static api::openapi::Tag documentation();

    // The document as docs/openapi.json holds it, byte for byte (scripts/openapi.sh saves this response)
    drogon::Task<drogon::HttpResponsePtr> openApi(drogon::HttpRequestPtr request) const;
    // Scalar API reference, loaded from a CDN, reading /openapi.json
    drogon::Task<drogon::HttpResponsePtr> page(drogon::HttpRequestPtr request) const;

private:
    std::string documentText_;
};

} // namespace tripsplit::docs
