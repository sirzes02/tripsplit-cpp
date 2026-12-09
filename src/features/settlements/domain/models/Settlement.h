#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace tripsplit::settlements {

// A payment from one participant of a trip to another that settles (part of) what the first one owes.
struct Settlement {
    std::string id;
    std::string tripId;
    // Who paid and who received the money; never the same participant.
    std::string fromParticipantId;
    std::string toParticipantId;
    // Money is always an integer number of cents (minor units), never a floating point number.
    std::int64_t amountCents = 0;
    // ISO 4217, three uppercase letters: "COP", "USD".
    std::string currencyCode;
    // When it was paid, as the client says; createdAt is when the server stored it.
    std::chrono::sys_seconds paidAt{};
    std::optional<std::string> note;
    std::chrono::sys_seconds createdAt{};
    std::chrono::sys_seconds updatedAt{};
    // Starts at 1 and goes up by one on every update; clients send it back (If-Match) to avoid overwriting changes.
    std::int64_t version = 1;
};

} // namespace tripsplit::settlements
