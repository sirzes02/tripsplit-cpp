#include "features/settlements/api/dto/SettlementDto.h"

#include "api/json/JsonFields.h"
#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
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

} // namespace tripsplit::settlements
