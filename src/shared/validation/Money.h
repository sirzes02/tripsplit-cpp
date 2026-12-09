#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace tripsplit::shared {

// The largest amount accepted, in cents: 10^10 in major units, room for currencies such as COP.
inline constexpr std::int64_t kMaxAmountCents = 1'000'000'000'000;

// Checks an amount in cents (minor units): 1 to kMaxAmountCents. Throws ValidationError naming the field.
void requireAmountCents(const std::string& field, std::int64_t amountCents);

// The currency code ready to store: trimmed and in uppercase. Throws ValidationError naming the field unless it is
// three letters A-Z. Whether ISO 4217 actually lists the code is not checked: the app only shows it.
[[nodiscard]] std::string requireCurrencyCode(const std::string& field, std::string_view code);

} // namespace tripsplit::shared
