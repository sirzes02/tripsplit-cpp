#pragma once

#include <optional>
#include <string>

namespace tripsplit::participants {

// The data a client provides to create or replace a participant. The trip comes from the URL; the repository assigns
// id and timestamps.
struct NewParticipant {
    std::string name;
    std::optional<std::string> email;
};

} // namespace tripsplit::participants
