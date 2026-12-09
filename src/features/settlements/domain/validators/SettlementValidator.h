#pragma once

#include <cstddef>

#include "features/settlements/domain/models/NewSettlement.h"

namespace tripsplit::settlements {

struct SettlementValidator {
    static constexpr std::size_t kMaxNoteLength = 200; // characters, not bytes

    // Returns the settlement ready to store: ids and note trimmed (a blank note is no note) and currencyCode in
    // uppercase. Throws shared::ValidationError when it breaks a business rule. Whether both participants belong to the
    // trip is checked by the repository, which has the data.
    [[nodiscard]] static NewSettlement validate(NewSettlement settlement);
};

} // namespace tripsplit::settlements
