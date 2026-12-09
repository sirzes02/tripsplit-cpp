#pragma once

#include <chrono>
#include <optional>
#include <string>

#include <json/value.h>

namespace tripsplit::api {

// Reading request bodies in DTOs. Each function throws shared::ValidationError with a message for the client.

// Throws unless the body is a JSON object ({ ... }).
void requireObject(const Json::Value& json);

// The field as a string; throws when it is missing or of another type.
[[nodiscard]] std::string requireString(const Json::Value& json, const std::string& field);

// The field as a string, or nullopt when it is missing or null; throws when it has another type.
[[nodiscard]] std::optional<std::string> optionalString(const Json::Value& json, const std::string& field);

// The field as a date (YYYY-MM-DD); throws when it is missing, not a string or not a valid date.
[[nodiscard]] std::chrono::year_month_day requireDate(const Json::Value& json, const std::string& field);

} // namespace tripsplit::api
