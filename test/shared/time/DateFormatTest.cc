#include "shared/time/DateFormat.h"

#include <chrono>
#include <string>

#include <drogon/drogon_test.h>

namespace {

using tripsplit::shared::formatDate;
using tripsplit::shared::formatTimestamp;
using tripsplit::shared::parseDate;
using tripsplit::shared::parseTimestamp;

std::chrono::year_month_day date(int year, unsigned month, unsigned day) {
    return std::chrono::year_month_day{std::chrono::year{year}, std::chrono::month{month}, std::chrono::day{day}};
}

std::chrono::sys_seconds timestamp(int year, unsigned month, unsigned day, int hours, int minutes, int seconds) {
    return std::chrono::sys_days{date(year, month, day)} + std::chrono::hours{hours} + std::chrono::minutes{minutes} +
           std::chrono::seconds{seconds};
}

} // namespace

// parseDate

DROGON_TEST(ParseDateReadsValidDate) {
    const auto parsed = parseDate("2027-01-10");

    REQUIRE(parsed.has_value());
    CHECK(*parsed == date(2027, 1, 10));
}

DROGON_TEST(ParseDateAcceptsLeapDayOnlyInLeapYears) {
    CHECK(parseDate("2028-02-29").has_value());
    CHECK(!parseDate("2027-02-29").has_value());
}

DROGON_TEST(ParseDateRejectsImpossibleDates) {
    CHECK(!parseDate("2027-13-01").has_value());
    CHECK(!parseDate("2027-00-10").has_value());
    CHECK(!parseDate("2027-04-31").has_value());
    CHECK(!parseDate("2027-01-00").has_value());
}

DROGON_TEST(ParseDateRejectsOtherFormats) {
    CHECK(!parseDate("").has_value());
    CHECK(!parseDate("2027-1-05").has_value());
    CHECK(!parseDate("2027/01/10").has_value());
    CHECK(!parseDate("10-01-2027").has_value());
    CHECK(!parseDate("2027-01-10T00:00:00Z").has_value());
    CHECK(!parseDate("abcd-ef-gh").has_value());
}

DROGON_TEST(ParseDateRejectsSignedNumbers) {
    CHECK(!parseDate("-027-01-10").has_value());
    CHECK(!parseDate("+027-01-10").has_value());
    CHECK(!parseDate("2027-+1-10").has_value());
}

// formatDate

DROGON_TEST(FormatDatePadsMonthAndDay) {
    CHECK(formatDate(date(2027, 1, 5)) == "2027-01-05");
}

DROGON_TEST(FormatDateRoundTripsWithParseDate) {
    const auto original = date(2028, 2, 29);
    const auto parsed = parseDate(formatDate(original));

    REQUIRE(parsed.has_value());
    CHECK(*parsed == original);
}

// parseTimestamp

DROGON_TEST(ParseTimestampReadsUtcTimestamp) {
    const auto parsed = parseTimestamp("2026-12-08T07:01:55Z");

    REQUIRE(parsed.has_value());
    CHECK(*parsed == timestamp(2026, 12, 8, 7, 1, 55));
}

DROGON_TEST(ParseTimestampRejectsOutOfRangeTimes) {
    CHECK(!parseTimestamp("2026-12-08T24:00:00Z").has_value());
    CHECK(!parseTimestamp("2026-12-08T07:60:00Z").has_value());
    CHECK(!parseTimestamp("2026-12-08T07:01:60Z").has_value());
    CHECK(!parseTimestamp("2026-02-30T07:01:55Z").has_value());
}

DROGON_TEST(ParseTimestampRejectsOtherFormats) {
    CHECK(!parseTimestamp("2026-12-08 07:01:55Z").has_value());
    CHECK(!parseTimestamp("2026-12-08T07:01:55").has_value());
    CHECK(!parseTimestamp("2026-12-08T07:01:55+02:00").has_value());
    CHECK(!parseTimestamp("2026-12-08").has_value());
}

// formatTimestamp

DROGON_TEST(FormatTimestampUsesIsoUtcFormat) {
    CHECK(formatTimestamp(timestamp(2026, 12, 8, 7, 1, 5)) == "2026-12-08T07:01:05Z");
}

DROGON_TEST(FormatTimestampRoundTripsWithParseTimestamp) {
    const auto original = timestamp(2026, 12, 31, 23, 59, 59);
    const auto parsed = parseTimestamp(formatTimestamp(original));

    REQUIRE(parsed.has_value());
    CHECK(*parsed == original);
}
