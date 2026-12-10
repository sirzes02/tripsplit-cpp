#include "features/settlements/api/dto/SettlementDto.h"

#include "api/json/JsonFields.h"
#include "api/openapi/Fields.h"
#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/validators/SettlementValidator.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::settlements {

NewSettlement SettlementDto::fromJson(const Json::Value& json) {
    api::requireObject(json);

    return NewSettlement{.fromParticipantId = api::requireString(json, "fromParticipantId"),
                         .toParticipantId = api::requireString(json, "toParticipantId"),
                         .amountCents = api::requireInt64(json, "amountCents"),
                         .currencyCode = api::requireString(json, "currencyCode"),
                         .paidAt = api::requireTimestamp(json, "paidAt"),
                         .note = api::optionalString(json, "note")};
}

Json::Value SettlementDto::toJson(const Settlement& settlement) {
    Json::Value json;
    json["id"] = settlement.id;
    json["tripId"] = settlement.tripId;
    json["fromParticipantId"] = settlement.fromParticipantId;
    json["toParticipantId"] = settlement.toParticipantId;
    json["amountCents"] = static_cast<Json::Int64>(settlement.amountCents);
    json["currencyCode"] = settlement.currencyCode;
    json["paidAt"] = shared::formatTimestamp(settlement.paidAt);
    json["note"] = settlement.note ? Json::Value(*settlement.note) : Json::Value(Json::nullValue);
    json["createdAt"] = shared::formatTimestamp(settlement.createdAt);
    json["updatedAt"] = shared::formatTimestamp(settlement.updatedAt);
    json["version"] = static_cast<Json::Int64>(settlement.version);

    return json;
}

api::openapi::Schema SettlementDto::schema() {
    using api::openapi::Schema;
    namespace fields = api::openapi::fields;

    return Schema::object("A payment between two participants that settles part of what one owes the other")
        .property("id", fields::id("Id of the settlement"))
        .property("tripId", fields::id("Id of the trip"))
        .property("fromParticipantId", fields::id("Id of the participant who paid"))
        .property("toParticipantId", fields::id("Id of the participant who received the money"))
        .property("amountCents", fields::amountCents("What was paid"))
        .property("currencyCode", fields::currencyCode())
        .property("paidAt", fields::timestamp("When it was paid"))
        .property("note", Schema::string("A note about the payment; null when it has none")
                              .maxLength(SettlementValidator::kMaxNoteLength)
                              .nullable())
        .property("createdAt", fields::timestamp("When it was created"))
        .property("updatedAt", fields::timestamp("When it last changed"))
        .property("version", fields::version());
}

api::openapi::Schema SettlementDto::inputSchema() {
    using api::openapi::Schema;
    namespace fields = api::openapi::fields;

    return Schema::object("A new settlement, or every field of a settlement when replacing it with PUT")
        .property("fromParticipantId", fields::id("Id of the participant of the trip who paid"))
        .property("toParticipantId", fields::id("Id of the participant of the trip who received the money; not "
                                                "fromParticipantId"))
        .property("amountCents", fields::amountCents("What was paid"))
        .property("currencyCode", fields::currencyCode())
        .property("paidAt", fields::timestamp("When it was paid"))
        .property("note",
                  Schema::string("A note about the payment, at most " +
                                 std::to_string(SettlementValidator::kMaxNoteLength) +
                                 " characters; missing, null or blank for none")
                      .maxLength(SettlementValidator::kMaxNoteLength)
                      .nullable(),
                  Schema::Presence::Optional);
}

} // namespace tripsplit::settlements
