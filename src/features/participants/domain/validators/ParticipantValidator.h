#pragma once

#include <cstddef>

#include "features/participants/domain/models/NewParticipant.h"

namespace tripsplit::participants {

struct ParticipantValidator {
    static constexpr std::size_t kMaxNameLength = 64;   // characters, not bytes
    static constexpr std::size_t kMaxEmailLength = 254; // longest address SMTP accepts (RFC 5321)

    // Returns the participant ready to store: name trimmed; email trimmed and in lowercase, or nullopt when it is
    // missing or blank. Throws shared::ValidationError when the participant breaks a business rule.
    [[nodiscard]] static NewParticipant validate(NewParticipant participant);
};

} // namespace tripsplit::participants
