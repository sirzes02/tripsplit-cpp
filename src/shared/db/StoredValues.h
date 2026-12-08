#pragma once

#include <chrono>
#include <string>

namespace tripsplit::shared {

// Dates and timestamps read back from the database, used by the data mappers. The server wrote them, so a value that
// does not parse means corrupt data (a bug, not a client error): they throw std::runtime_error, which becomes a 500.
// table names where the value came from, for the log.

[[nodiscard]] std::chrono::year_month_day parseStoredDate(const std::string& text, const std::string& table);
[[nodiscard]] std::chrono::sys_seconds parseStoredTimestamp(const std::string& text, const std::string& table);

} // namespace tripsplit::shared
