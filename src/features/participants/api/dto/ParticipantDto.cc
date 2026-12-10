#include "features/participants/api/dto/ParticipantDto.h"

#include <json/value.h>

#include "api/json/JsonFields.h"
#include "api/openapi/Fields.h"
#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/validators/ParticipantValidator.h"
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

api::openapi::Schema ParticipantDto::schema() {
    using api::openapi::Schema;
    namespace fields = api::openapi::fields;

    return Schema::object("A person who takes part in a trip")
        .property("id", fields::id("Id of the participant"))
        .property("tripId", fields::id("Id of the trip"))
        .property("name", fields::text("Name of the participant", ParticipantValidator::kMaxNameLength))
        .property("email", Schema::string("Email address, in lowercase; null when the participant has none")
                               .format("email")
                               .maxLength(ParticipantValidator::kMaxEmailLength)
                               .nullable())
        .property("createdAt", fields::timestamp("When it was created"))
        .property("updatedAt", fields::timestamp("When it last changed"))
        .property("version", fields::version());
}

api::openapi::Schema ParticipantDto::inputSchema() {
    using api::openapi::Schema;
    namespace fields = api::openapi::fields;

    return Schema::object("A new participant, or every field of a participant when replacing it with PUT")
        .property("name", fields::text("Name of the participant", ParticipantValidator::kMaxNameLength))
        .property("email",
                  Schema::string("Email address, unique in the trip regardless of case; missing or null for none")
                      .format("email")
                      .maxLength(ParticipantValidator::kMaxEmailLength)
                      .nullable(),
                  Schema::Presence::Optional);
}

} // namespace tripsplit::participants
