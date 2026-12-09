#pragma once

#include <json/value.h>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"

namespace tripsplit::settlements {

// Request and response bodies of the settlements API. Lists use api::PageJson with toJson(Settlement) for each item.
struct SettlementDto {
    // note is optional: missing or null means no note.
    [[nodiscard]] static NewSettlement fromJson(const Json::Value& json);
    // note is null when the settlement has none.
    [[nodiscard]] static Json::Value toJson(const Settlement& settlement);
};

} // namespace tripsplit::settlements
