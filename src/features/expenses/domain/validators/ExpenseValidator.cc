#include "features/expenses/domain/validators/ExpenseValidator.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "features/expenses/domain/models/ExpenseShare.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/services/ExpenseSplitter.h"
#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"
#include "shared/validation/RequiredText.h"

namespace tripsplit::expenses {

namespace {

std::string toUpperAscii(std::string text) {
    std::ranges::transform(text, text.begin(),
                           [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
    return text;
}

// Three letters A-Z. Whether ISO 4217 actually lists the code is not checked: the app only shows it.
bool isCurrencyCode(std::string_view code) {
    return code.size() == 3 &&
           std::ranges::all_of(code, [](unsigned char character) { return character >= 'A' && character <= 'Z'; });
}

void validateShares(const std::vector<ExpenseShare>& shares) {
    if (shares.empty()) {
        throw shared::ValidationError("shares must have at least one participant");
    }

    if (shares.size() > ExpenseValidator::kMaxShares) {
        throw shared::ValidationError("shares must have at most " + std::to_string(ExpenseValidator::kMaxShares) +
                                      " participants");
    }

    std::set<std::string_view> participantsIds;
    std::int64_t totalBasisPoints = 0;

    for (const auto& share : shares) {
        if (share.participantId.empty()) {
            throw shared::ValidationError("participantId is required in every share");
        }

        if (share.shareBasisPoints < 1 || share.shareBasisPoints > ExpenseSplitter::kWholeBasisPoints) {
            throw shared::ValidationError("shareBasisPoints must be between 1 and 10000");
        }

        if (!participantsIds.insert(share.participantId).second) {
            throw shared::ValidationError("shares must not repeat a participant");
        }

        totalBasisPoints += share.shareBasisPoints;
    }

    if (totalBasisPoints != ExpenseSplitter::kWholeBasisPoints) {
        throw shared::ValidationError("shareBasisPoints must add up to 10000 (100 %)");
    }
}

} // namespace

NewExpense ExpenseValidator::validate(NewExpense expense) {
    expense.description = shared::trim(expense.description);
    shared::requireText("description", expense.description, kMaxDescriptionLength);

    if (expense.amountCents < 1 || expense.amountCents > kMaxAmountCents) {
        throw shared::ValidationError("amountCents must be between 1 and " + std::to_string(kMaxAmountCents));
    }

    expense.currencyCode = toUpperAscii(shared::trim(expense.currencyCode));

    if (!isCurrencyCode(expense.currencyCode)) {
        throw shared::ValidationError("currencyCode must be a 3-letter ISO 4217 code, such as COP or USD");
    }

    expense.paidByParticipantId = shared::trim(expense.paidByParticipantId);

    if (expense.paidByParticipantId.empty()) {
        throw shared::ValidationError("paidByParticipantId is required");
    }

    for (auto& share : expense.shares) {
        share.participantId = shared::trim(share.participantId);
    }

    validateShares(expense.shares);
    expense.shares = ExpenseSplitter::split(expense.amountCents, std::move(expense.shares));

    return expense;
}

} // namespace tripsplit::expenses
