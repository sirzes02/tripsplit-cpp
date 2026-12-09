#include "api/json/JsonFields.h"

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

#include "shared/errors/ValidationError.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::api {

void requireObject(const Json::Value& json) {
    if (!json.isObject()) {
        throw shared::ValidationError("body must be a JSON object");
    }
}

std::string requireString(const Json::Value& json, const std::string& field) {
    const Json::Value& value = json[field];

    if (!value.isString()) {
        throw shared::ValidationError(field + " must be a string");
    }

    return value.asString();
}

std::optional<std::string> optionalString(const Json::Value& json, const std::string& field) {
    if (!json.isMember(field) || json[field].isNull()) {
        return std::nullopt;
    }

    return requireString(json, field);
}

std::chrono::year_month_day requireDate(const Json::Value& json, const std::string& field) {
    const auto date = shared::parseDate(requireString(json, field));

    if (!date) {
        throw shared::ValidationError(field + " must be a date (YYYY-MM-DD)");
    }

    return *date;
}

std::int64_t requireInt64(const Json::Value& json, const std::string& field) {
    const Json::Value& value = json[field];

    if (!value.isInt64()) {
        throw shared::ValidationError(field + " must be an integer");
    }

    return value.asInt64();
}

std::chrono::sys_seconds requireTimestamp(const Json::Value& json, const std::string& field) {
    const auto timestamp = shared::parseTimestamp(requireString(json, field));

    if (!timestamp) {
        throw shared::ValidationError(field + " must be a timestamp (YYYY-MM-DDTHH:MM:SSZ)");
    }

    return *timestamp;
}

const Json::Value& requireArray(const Json::Value& json, const std::string& field) {
    const Json::Value& value = json[field];

    if (!value.isArray()) {
        throw shared::ValidationError(field + " must be an array");
    }

    return value;
}

} // namespace tripsplit::api
