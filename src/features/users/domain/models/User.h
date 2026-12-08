#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace tripsplit::users {

struct User {
    std::string id;
    std::string name;
    // Trimmed and in lowercase; no two users share it.
    std::string email;
    std::chrono::sys_seconds createdAt{};
    std::chrono::sys_seconds updatedAt{};
    // Starts at 1 and goes up by one on every update; clients send it back (If-Match) to avoid overwriting changes.
    std::int64_t version = 1;
};

} // namespace tripsplit::users
