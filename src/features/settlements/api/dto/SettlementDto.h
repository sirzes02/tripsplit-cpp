#pragma once

#include <json/value.h>

#include "api/openapi/Schema.h"
#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"

namespace tripsplit::settlements {

// Request and response bodies of the settlements API. Lists use api::PageJson with toJson(Settlement) for each item.
struct SettlementDto {
    // note is optional: missing or null means no note.
    [[nodiscard]] static NewSettlement fromJson(const Json::Value& json);
    // note is null when the settlement has none.
    [[nodiscard]] static Json::Value toJson(const Settlement& settlement);

    // OpenAPI schemas of the bodies (docs/openapi.json, api::openapi::DocumentedInputDto): Settlement is what toJson
    // writes, SettlementInput what fromJson reads. SettlementDtoTest checks them against both.
    static constexpr auto kSchemaName = "Settlement";
    [[nodiscard]] static api::openapi::Schema schema();
    [[nodiscard]] static api::openapi::Schema inputSchema();
};

} // namespace tripsplit::settlements
