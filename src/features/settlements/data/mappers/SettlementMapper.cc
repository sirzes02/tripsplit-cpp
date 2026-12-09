#include "features/settlements/data/mappers/SettlementMapper.h"

#include <optional>

#include "features/settlements/domain/models/Settlement.h"
#include "shared/db/StoredValues.h"
#include "shared/time/DateFormat.h"
#include <Settlements.h>

namespace tripsplit::settlements {

namespace {

constexpr auto kTable = "settlements";

} // namespace

Settlement SettlementMapper::toDomain(const drogon_model::sqlite3::Settlements& model) {
    // note is NULL when the client sent none: the generated getter gives an empty pointer then
    const auto& note = model.getNote();

    return Settlement{
        .id = model.getValueOfId(),
        .tripId = model.getValueOfTripId(),
        .fromParticipantId = model.getValueOfFromParticipantId(),
        .toParticipantId = model.getValueOfToParticipantId(),
        .amountCents = model.getValueOfAmountCents(),
        .currencyCode = model.getValueOfCurrencyCode(),
        .paidAt = shared::parseStoredTimestamp(model.getValueOfPaidAt(), kTable),
        .note = note ? std::optional(*note) : std::nullopt,
        .createdAt = shared::parseStoredTimestamp(model.getValueOfCreatedAt(), kTable),
        .updatedAt = shared::parseStoredTimestamp(model.getValueOfUpdatedAt(), kTable),
        .version = model.getValueOfVersion(),
    };
}

drogon_model::sqlite3::Settlements SettlementMapper::toModel(const Settlement& settlement) {
    drogon_model::sqlite3::Settlements model;
    model.setId(settlement.id);
    model.setTripId(settlement.tripId);
    model.setFromParticipantId(settlement.fromParticipantId);
    model.setToParticipantId(settlement.toParticipantId);
    model.setAmountCents(settlement.amountCents);
    model.setCurrencyCode(settlement.currencyCode);
    model.setPaidAt(shared::formatTimestamp(settlement.paidAt));

    if (settlement.note) {
        model.setNote(*settlement.note);
    } else {
        model.setNoteToNull();
    }

    model.setCreatedAt(shared::formatTimestamp(settlement.createdAt));
    model.setUpdatedAt(shared::formatTimestamp(settlement.updatedAt));
    model.setVersion(settlement.version);

    return model;
}

} // namespace tripsplit::settlements
