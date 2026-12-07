#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace tripsplit::shared {

// "YYYY-MM-DD"
[[nodiscard]] std::optional<std::chrono::year_month_day> parseDate(std::string_view text);
[[nodiscard]] std::string formatDate(const std::chrono::year_month_day& date);

// "YYYY-MM-DDTHH:MM:SSZ" (UTC)
[[nodiscard]] std::optional<std::chrono::sys_seconds> parseTimestamp(std::string_view text);
[[nodiscard]] std::string formatTimestamp(std::chrono::sys_seconds timestamp);

} // namespace tripsplit::shared
