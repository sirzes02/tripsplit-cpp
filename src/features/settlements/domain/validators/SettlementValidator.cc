#include "features/settlements/domain/validators/SettlementValidator.h"

#include <optional>
#include <string>

#include "features/settlements/domain/models/NewSettlement.h"
#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"
#include "shared/validation/Money.h"

namespace tripsplit::settlements {

namespace {

std::string requireParticipantId(const std::string& field, const std::string& participantId) {
    std::string trimmed = shared::trim(participantId);

    if (trimmed.empty()) {
        throw shared::ValidationError(field + " is required");
    }

    return trimmed;
}

// The note ready to store, or nullopt when there is none: a blank note means the same as no note.
std::optional<std::string> validateNote(const std::optional<std::string>& note) {
    if (!note) {
        return std::nullopt;
    }

    std::string trimmed = shared::trim(*note);

    if (trimmed.empty()) {
        return std::nullopt;
    }

    if (shared::characterCount(trimmed) > SettlementValidator::kMaxNoteLength) {
        throw shared::ValidationError("note must be at most " + std::to_string(SettlementValidator::kMaxNoteLength) +
                                      " characters");
    }

    return trimmed;
}

} // namespace

NewSettlement SettlementValidator::validate(NewSettlement settlement) {
    settlement.fromParticipantId = requireParticipantId("fromParticipantId", settlement.fromParticipantId);
    settlement.toParticipantId = requireParticipantId("toParticipantId", settlement.toParticipantId);

    if (settlement.fromParticipantId == settlement.toParticipantId) {
        throw shared::ValidationError("fromParticipantId and toParticipantId must be different participants");
    }

    shared::requireAmountCents("amountCents", settlement.amountCents);
    settlement.currencyCode = shared::requireCurrencyCode("currencyCode", settlement.currencyCode);
    settlement.note = validateNote(settlement.note);

    return settlement;
}

} // namespace tripsplit::settlements
