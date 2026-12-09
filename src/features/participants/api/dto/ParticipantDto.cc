#include "features/participants/api/dto/ParticipantDto.h"

#include <json/value.h>

#include "api/json/JsonFields.h"
#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::participants {

NewParticipant ParticipantDto::fromJson(const Json::Value& json) {
    api::requireObject(json);

    return NewParticipant{.name = api::requireString(json, "name"), .email = api::optionalString(json, "email")};
}

Json::Value ParticipantDto::toJson(const Participant& participant) {
    Json::Value json;
    json["id"] = participant.id;
    json["tripId"] = participant.tripId;
    json["name"] = participant.name;
    json["email"] = participant.email ? Json::Value(*participant.email) : Json::Value(Json::nullValue);
    json["createdAt"] = shared::formatTimestamp(participant.createdAt);
    json["updatedAt"] = shared::formatTimestamp(participant.updatedAt);
    json["version"] = static_cast<Json::Int64>(participant.version);

    return json;
}

} // namespace tripsplit::participants
