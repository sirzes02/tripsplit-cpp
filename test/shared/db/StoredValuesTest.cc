#include "shared/db/StoredValues.h"

#include <chrono>
#include <stdexcept>

#include <drogon/drogon_test.h>

namespace {

using tripsplit::shared::parseStoredDate;
using tripsplit::shared::parseStoredTimestamp;

} // namespace

DROGON_TEST(StoredValuesParsesDate) {
    using namespace std::chrono;
    const year_month_day expected{year{2027}, January, day{10}};

    CHECK(parseStoredDate("2027-01-10", "trips") == expected);
}

DROGON_TEST(StoredValuesParsesTimestamp) {
    using namespace std::chrono;
    const sys_seconds expected = sys_days{year{2027} / January / day{10}} + hours{8} + minutes{30};

    CHECK(parseStoredTimestamp("2027-01-10T08:30:00Z", "trips") == expected);
}

DROGON_TEST(StoredValuesRejectsCorruptValues) {
    CHECK_THROWS_AS((void)parseStoredDate("not a date", "trips"), std::runtime_error);
    CHECK_THROWS_AS((void)parseStoredTimestamp("2027-01-10", "trips"), std::runtime_error);
}
