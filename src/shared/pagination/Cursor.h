#pragma once

#include <chrono>
#include <string>

namespace tripsplit::shared {

// Position in a list ordered newest first (by createdAt, then id): the last item of a page.
// The next page starts right after it. Any entity with a creation time and an id can be paginated with it.
struct Cursor {
    std::chrono::sys_seconds createdAt;
    std::string id;

    bool operator==(const Cursor&) const = default;
};

} // namespace tripsplit::shared
