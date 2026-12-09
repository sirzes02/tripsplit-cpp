#pragma once

#include "Participants.h"
#include "features/participants/domain/models/Participant.h"

namespace tripsplit::participants {

struct ParticipantMapper {
    [[nodiscard]] static Participant toDomain(const drogon_model::sqlite3::Participants& model);
    [[nodiscard]] static drogon_model::sqlite3::Participants toModel(const Participant& participant);
};

} // namespace tripsplit::participants
