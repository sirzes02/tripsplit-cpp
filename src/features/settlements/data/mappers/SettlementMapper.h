#pragma once

#include "features/settlements/domain/models/Settlement.h"
#include <Settlements.h>

namespace tripsplit::settlements {

struct SettlementMapper {
    [[nodiscard]] static Settlement toDomain(const drogon_model::sqlite3::Settlements& model);
    [[nodiscard]] static drogon_model::sqlite3::Settlements toModel(const Settlement& settlement);
};

} // namespace tripsplit::settlements
