#pragma once

#include <json/value.h>

#include "api/openapi/Schema.h"
#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"

namespace tripsplit::participants {

// Request and response bodies of the participants API. Lists use api::PageJson with toJson(Participant) for each item.
struct ParticipantDto {
    // email is optional: it may be missing or null.
    [[nodiscard]] static NewParticipant fromJson(const Json::Value& json);
    // email is null when the participant has none.
    [[nodiscard]] static Json::Value toJson(const Participant& participant);

    // OpenAPI schemas of the bodies (docs/openapi.json, api::openapi::DocumentedInputDto): Participant is what toJson
    // writes, ParticipantInput what fromJson reads. ParticipantDtoTest checks them against both.
    static constexpr auto kSchemaName = "Participant";
    [[nodiscard]] static api::openapi::Schema schema();
    [[nodiscard]] static api::openapi::Schema inputSchema();
};

} // namespace tripsplit::participants
