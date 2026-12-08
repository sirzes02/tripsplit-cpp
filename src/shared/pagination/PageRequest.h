#pragma once

#include <cstddef>
#include <optional>

#include "shared/pagination/Cursor.h"

namespace tripsplit::shared {

// What a client asks of a paginated list. The page size rules are the same for every list.
struct PageRequest {
    static constexpr int kDefaultLimit = 20;
    static constexpr int kMaxLimit = 100;

    std::optional<int> limit;    // as sent by the client; std::nullopt when not sent
    std::optional<Cursor> after; // the nextCursor of the previous page; std::nullopt for the first page

    // The page size to use: kDefaultLimit when not sent. Throws ValidationError when outside 1..kMaxLimit.
    [[nodiscard]] std::size_t resolvedLimit() const;
};

} // namespace tripsplit::shared
