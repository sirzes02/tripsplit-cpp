#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace tripsplit::participants {

// A person who shares the expenses of one trip. Not an account: just a name and, optionally, an email.
struct Participant {
    std::string id;
    std::string tripId;
    std::string name;
    // Trimmed and in lowercase; no two participants of the same trip share it. nullopt when not given.
    std::optional<std::string> email;
    std::chrono::sys_seconds createdAt{};
    std::chrono::sys_seconds updatedAt{};
    // Starts at 1 and goes up by one on every update; clients send it back (If-Match) to avoid overwriting changes.
    std::int64_t version = 1;
};

} // namespace tripsplit::participants
