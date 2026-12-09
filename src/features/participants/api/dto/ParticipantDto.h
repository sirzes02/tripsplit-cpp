#pragma once

#include <json/value.h>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"

namespace tripsplit::participants {

// Request and response bodies of the participants API. Lists use api::PageJson with toJson(Participant) for each item.
struct ParticipantDto {
    // email is optional: it may be missing or null.
    [[nodiscard]] static NewParticipant fromJson(const Json::Value& json);
    // email is null when the participant has none.
    [[nodiscard]] static Json::Value toJson(const Participant& participant);
};

} // namespace tripsplit::participants
