#include "shared/time/DateFormat.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <format>
#include <string>

namespace tripsplit::shared {

namespace {

// Digits only: from_chars alone would accept a sign, so "-027-01-10" would parse as year -27.
std::optional<int> parseNumber(std::string_view text) {
    const auto isDigit = [](char character) { return character >= '0' && character <= '9'; };

    if (text.empty() || !std::ranges::all_of(text, isDigit)) {
        return std::nullopt;
    }

    int value = 0;
    const char* end = text.data() + text.size();
    // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage): from_chars stops at end, no terminator needed
    const auto [ptr, error] = std::from_chars(text.data(), end, value);

    if (error != std::errc{} || ptr != end) {
        return std::nullopt;
    }

    return value;
}

} // namespace

std::optional<std::chrono::year_month_day> parseDate(std::string_view text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return std::nullopt;
    }

    const auto year = parseNumber(text.substr(0, 4));
    const auto month = parseNumber(text.substr(5, 2));
    const auto day = parseNumber(text.substr(8, 2));

    if (!year || !month || !day || *month < 1 || *day < 1) {
        return std::nullopt;
    }

    const std::chrono::year_month_day date{
        std::chrono::year{*year},
        std::chrono::month{static_cast<unsigned>(*month)},
        std::chrono::day{static_cast<unsigned>(*day)},
    };

    if (!date.ok()) {
        return std::nullopt;
    }

    return date;
}

std::string formatDate(const std::chrono::year_month_day& date) {
    return std::format("{:%F}", date);
}

std::optional<std::chrono::sys_seconds> parseTimestamp(std::string_view text) {
    if (text.size() != 20 || text[10] != 'T' || text[13] != ':' || text[16] != ':' || text[19] != 'Z') {
        return std::nullopt;
    }

    const auto date = parseDate(text.substr(0, 10));
    const auto hours = parseNumber(text.substr(11, 2));
    const auto minutes = parseNumber(text.substr(14, 2));
    const auto seconds = parseNumber(text.substr(17, 2));

    if (!date || !hours || !minutes || !seconds || *hours < 0 || *hours > 23 || *minutes < 0 || *minutes > 59 ||
        *seconds < 0 || *seconds > 59) {
        return std::nullopt;
    }

    return std::chrono::sys_days{*date} + std::chrono::hours{*hours} + std::chrono::minutes{*minutes} +
           std::chrono::seconds{*seconds};
}

std::string formatTimestamp(std::chrono::sys_seconds timestamp) {
    return std::format("{:%FT%TZ}", timestamp);
}

} // namespace tripsplit::shared
