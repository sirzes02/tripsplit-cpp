#include "shared/validation/Money.h"

#include <algorithm>
#include <string>

#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"

namespace tripsplit::shared {

void requireAmountCents(const std::string& field, std::int64_t amountCents) {
    if (amountCents < 1 || amountCents > kMaxAmountCents) {
        throw ValidationError(field + " must be between 1 and " + std::to_string(kMaxAmountCents));
    }
}

std::string requireCurrencyCode(const std::string& field, std::string_view code) {
    std::string normalized = toUpperAscii(trim(code));
    const bool isThreeLetters = normalized.size() == 3 && std::ranges::all_of(normalized, [](unsigned char character) {
                                    return character >= 'A' && character <= 'Z';
                                });

    if (!isThreeLetters) {
        throw ValidationError(field + " must be a 3-letter ISO 4217 code, such as COP or USD");
    }

    return normalized;
}

} // namespace tripsplit::shared
