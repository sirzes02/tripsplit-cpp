#include "shared/db/StoredValues.h"

#include <chrono>
#include <stdexcept>
#include <string>

#include "shared/time/DateFormat.h"

namespace tripsplit::shared {

std::chrono::year_month_day parseStoredDate(const std::string& text, const std::string& table) {
    const auto date = parseDate(text);

    if (!date) {
        throw std::runtime_error("Invalid date stored in " + table + ": " + text);
    }

    return *date;
}

std::chrono::sys_seconds parseStoredTimestamp(const std::string& text, const std::string& table) {
    const auto timestamp = parseTimestamp(text);

    if (!timestamp) {
        throw std::runtime_error("Invalid timestamp stored in " + table + ": " + text);
    }

    return *timestamp;
}

} // namespace tripsplit::shared
