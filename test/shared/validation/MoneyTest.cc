#include "shared/validation/Money.h"

#include <cstdint>
#include <string>

#include <drogon/drogon_test.h>

#include "shared/errors/ValidationError.h"

namespace {

using tripsplit::shared::kMaxAmountCents;
using tripsplit::shared::requireAmountCents;
using tripsplit::shared::requireCurrencyCode;
using tripsplit::shared::ValidationError;

// The message of the ValidationError thrown by requireAmountCents, or "" if it does not throw.
std::string amountError(std::int64_t amountCents) {
    try {
        requireAmountCents("amountCents", amountCents);
    } catch (const ValidationError& error) {
        return error.what();
    }

    return "";
}

// The message of the ValidationError thrown by requireCurrencyCode, or "" if it does not throw.
std::string currencyError(const std::string& code) {
    try {
        (void)requireCurrencyCode("currencyCode", code);
    } catch (const ValidationError& error) {
        return error.what();
    }

    return "";
}

} // namespace

// requireAmountCents

DROGON_TEST(MoneyAcceptsAmountsFromOneToMax) {
    CHECK(amountError(1).empty());
    CHECK(amountError(kMaxAmountCents).empty());
}

DROGON_TEST(MoneyRejectsAmountsOutOfRangeNamingTheField) {
    const std::string expected = "amountCents must be between 1 and 1000000000000";

    CHECK(amountError(0) == expected);
    CHECK(amountError(-1) == expected);
    CHECK(amountError(kMaxAmountCents + 1) == expected);
}

// requireCurrencyCode

DROGON_TEST(MoneyNormalizesCurrencyCode) {
    CHECK(requireCurrencyCode("currencyCode", "COP") == "COP");
    CHECK(requireCurrencyCode("currencyCode", " usd ") == "USD");
    CHECK(requireCurrencyCode("currencyCode", "eUr") == "EUR");
}

DROGON_TEST(MoneyRejectsCurrencyCodesThatAreNotThreeLettersNamingTheField) {
    const std::string expected = "currencyCode must be a 3-letter ISO 4217 code, such as COP or USD";

    for (const char* code : {"", "   ", "CO", "COPS", "C0P", "C P", "ÑAB"}) {
        CHECK(currencyError(code) == expected);
    }
}
