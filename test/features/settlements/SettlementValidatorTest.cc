#include "features/settlements/domain/validators/SettlementValidator.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include <drogon/drogon_test.h>

#include "features/settlements/domain/models/NewSettlement.h"
#include "shared/errors/ValidationError.h"
#include "shared/validation/Money.h"
#include "support/SettlementTestData.h"

namespace {

using tripsplit::settlements::NewSettlement;
using tripsplit::settlements::SettlementValidator;
using tripsplit::settlements::testdata::kAnaId;
using tripsplit::settlements::testdata::kLuisId;
using tripsplit::settlements::testdata::makeNewSettlement;
using tripsplit::shared::ValidationError;

// Each change breaks one rule of an otherwise valid settlement
using Change = std::function<void(NewSettlement&)>;

NewSettlement changed(const Change& change) {
    auto settlement = makeNewSettlement();
    change(settlement);
    return settlement;
}

// The message of the ValidationError thrown by validate, or "" if it does not throw.
std::string validationError(const Change& change) {
    try {
        (void)SettlementValidator::validate(changed(change));
    } catch (const ValidationError& error) {
        return error.what();
    }

    return "";
}

} // namespace

DROGON_TEST(SettlementValidatorReturnsNormalizedSettlement) {
    const auto valid = SettlementValidator::validate(changed([](NewSettlement& settlement) {
        settlement.fromParticipantId = "  participant-luis ";
        settlement.toParticipantId = " participant-ana  ";
        settlement.currencyCode = " cop ";
        settlement.note = "  Dinner  ";
    }));

    CHECK(valid.fromParticipantId == kLuisId);
    CHECK(valid.toParticipantId == kAnaId);
    CHECK(valid.currencyCode == "COP");
    CHECK(valid.note == "Dinner");
}

DROGON_TEST(SettlementValidatorTreatsBlankNoteAsNoNote) {
    CHECK(!SettlementValidator::validate(changed([](NewSettlement& settlement) {
               settlement.note = "   ";
           })).note.has_value());
    CHECK(!SettlementValidator::validate(changed([](NewSettlement& settlement) {
               settlement.note.reset();
           })).note.has_value());
}

DROGON_TEST(SettlementValidatorAcceptsLimits) {
    CHECK_NOTHROW((void)SettlementValidator::validate(changed([](NewSettlement& settlement) {
        settlement.amountCents = tripsplit::shared::kMaxAmountCents;
        settlement.note = std::string(SettlementValidator::kMaxNoteLength, 'a');
    })));
    CHECK_NOTHROW((void)SettlementValidator::validate(changed([](NewSettlement& settlement) {
        settlement.amountCents = 1;
        settlement.note = "";

        for (std::size_t i = 0; i < SettlementValidator::kMaxNoteLength; ++i) {
            settlement.note->append("ñ"); // 200 characters, 400 bytes: the limit counts characters
        }
    })));
}

DROGON_TEST(SettlementValidatorRejectsMissingParticipants) {
    CHECK(validationError([](NewSettlement& settlement) { settlement.fromParticipantId = "  "; }) ==
          "fromParticipantId is required");
    CHECK(validationError([](NewSettlement& settlement) { settlement.toParticipantId = ""; }) ==
          "toParticipantId is required");
}

DROGON_TEST(SettlementValidatorRejectsSameParticipantOnBothSides) {
    CHECK(validationError([](NewSettlement& settlement) { settlement.toParticipantId = " participant-luis "; }) ==
          "fromParticipantId and toParticipantId must be different participants");
}

DROGON_TEST(SettlementValidatorRejectsNoteTooLong) {
    CHECK(validationError([](NewSettlement& settlement) {
              settlement.note = std::string(SettlementValidator::kMaxNoteLength + 1, 'a');
          }) == "note must be at most 200 characters");
}

DROGON_TEST(SettlementValidatorRejectsInvalidMoney) {
    const std::vector<Change> changes{
        [](NewSettlement& settlement) { settlement.amountCents = 0; },
        [](NewSettlement& settlement) { settlement.amountCents = -100; },
        [](NewSettlement& settlement) { settlement.amountCents = tripsplit::shared::kMaxAmountCents + 1; },
        [](NewSettlement& settlement) { settlement.currencyCode = "CO"; },
        [](NewSettlement& settlement) { settlement.currencyCode = "C0P"; },
        [](NewSettlement& settlement) { settlement.currencyCode = ""; },
    };

    for (const auto& change : changes) {
        CHECK_THROWS_AS((void)SettlementValidator::validate(changed(change)), ValidationError);
    }
}
