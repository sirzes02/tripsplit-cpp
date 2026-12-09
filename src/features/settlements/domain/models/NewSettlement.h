#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace tripsplit::settlements {

// The data a client provides to create or replace a settlement. The trip comes from the URL; the repository assigns
// id and timestamps.
struct NewSettlement {
    std::string fromParticipantId;
    std::string toParticipantId;
    std::int64_t amountCents = 0;
    std::string currencyCode;
    std::chrono::sys_seconds paidAt{};
    std::optional<std::string> note;
};

} // namespace tripsplit::settlements
