#pragma once

#include <optional>
#include <vector>

#include "shared/pagination/Cursor.h"

namespace tripsplit::shared {

template <typename T> struct Page {
    std::vector<T> items;             // newest first
    std::optional<Cursor> nextCursor; // std::nullopt on the last page
};

} // namespace tripsplit::shared
