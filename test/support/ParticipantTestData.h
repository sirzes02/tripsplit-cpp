#pragma once

#include <optional>
#include <string>
#include <utility>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"

namespace tripsplit::participants::testdata {

inline constexpr auto kTripId = "trip-1";

inline NewParticipant makeNewParticipant(std::optional<std::string> email = "ana@example.com") {
    return NewParticipant{.name = "Ana", .email = std::move(email)};
}

inline Participant makeParticipant(std::string id, std::optional<std::string> email = "ana@example.com",
                                   std::string tripId = kTripId) {
    return Participant{
        .id = std::move(id),
        .tripId = std::move(tripId),
        .name = "Ana",
        .email = std::move(email),
        .createdAt = {},
        .updatedAt = {},
        .version = 1,
    };
}

} // namespace tripsplit::participants::testdata
