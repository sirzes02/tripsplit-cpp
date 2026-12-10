#pragma once

#include <optional>
#include <string>
#include <string_view>

#include <json/value.h>

namespace tripsplit::shared {

// JSON as text, the same way everywhere: one line with no indentation (stored values, error bodies).

[[nodiscard]] std::string toCompactJson(const Json::Value& json);
// JSON as text for people and diffs: two-space indentation, UTF-8 as is, and a final newline (docs/openapi.json).
[[nodiscard]] std::string toPrettyJson(const Json::Value& json);

// Any JSON value (object, array, string, ...); nullopt when the text is not valid JSON.
[[nodiscard]] std::optional<Json::Value> parseJson(std::string_view text);

} // namespace tripsplit::shared
