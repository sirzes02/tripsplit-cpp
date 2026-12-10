#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include <json/value.h>
#include <trantor/utils/Logger.h>

#include "shared/errors/ValidationError.h"

namespace tripsplit::testsupport {

namespace detail {

inline bool hasType(const Json::Value& value, const std::string& type) {
    if (type == "string") {
        return value.isString();
    }
    if (type == "integer") {
        return value.isIntegral() && !value.isBool();
    }
    if (type == "number") {
        return value.isNumeric() && !value.isBool();
    }
    if (type == "boolean") {
        return value.isBool();
    }
    if (type == "object") {
        return value.isObject();
    }
    if (type == "array") {
        return value.isArray();
    }
    if (type == "null") {
        return value.isNull();
    }
    return false;
}

inline void collectProblems(const Json::Value& schema, const Json::Value& value, const std::string& where,
                            std::vector<std::string>& problems) {
    const Json::Value& types = schema["type"];
    bool typeMatches = false;

    if (types.isArray()) {
        for (const auto& type : types) {
            typeMatches = typeMatches || hasType(value, type.asString());
        }
    } else {
        typeMatches = hasType(value, types.asString());
    }

    if (!typeMatches) {
        problems.push_back(where + " is not of type " + types.toStyledString());
        return;
    }

    if (schema.isMember("enum") && !value.isNull()) {
        bool listed = false;
        for (const auto& allowed : schema["enum"]) {
            listed = listed || allowed == value;
        }
        if (!listed) {
            problems.push_back(where + " is not one of its enum values");
        }
    }

    if (value.isObject()) {
        for (const auto& name : schema["required"]) {
            if (!value.isMember(name.asString())) {
                problems.push_back(where + "." + name.asString() + " is required by the schema but missing");
            }
        }
        for (const auto& name : value.getMemberNames()) {
            std::string field = where;
            field.append(".").append(name);

            if (schema["properties"].isMember(name)) {
                collectProblems(schema["properties"][name], value[name], field, problems);
            } else if (schema.isMember("additionalProperties")) {
                collectProblems(schema["additionalProperties"], value[name], field, problems);
            } else {
                problems.push_back(field + " is not in the schema");
            }
        }
    }

    if (value.isArray()) {
        for (Json::ArrayIndex index = 0; index < value.size(); ++index) {
            collectProblems(schema["items"], value[index], where + "[" + std::to_string(index) + "]", problems);
        }
    }
}

} // namespace detail

// How value does not fit a JSON Schema of api::openapi::Schema (types, enum, required, properties, map values,
// items), strictly:
// a property the schema does not list is a problem too, so a field added to a DTO without its schema is found. Empty
// when it fits. $ref is not followed: DTO schemas do not use it.
[[nodiscard]] inline std::vector<std::string> schemaProblems(const Json::Value& schema, const Json::Value& value) {
    std::vector<std::string> problems;
    detail::collectProblems(schema, value, "$", problems);

    return problems;
}

// Checks an input schema against the fromJson that reads it: sample (a body fromJson accepts, with every field it
// reads) must fit the schema, and taking out one top-level property must make parse throw a ValidationError exactly
// when the schema says that property is required.
template <typename Parse>
[[nodiscard]] std::vector<std::string> inputSchemaProblems(const Json::Value& schema, const Json::Value& sample,
                                                           Parse parse) {
    std::vector<std::string> problems = schemaProblems(schema, sample);
    std::vector<std::string> required;

    for (const auto& name : schema["required"]) {
        required.push_back(name.asString());
    }

    for (const auto& name : schema["properties"].getMemberNames()) {
        Json::Value without = sample;
        without.removeMember(name);

        bool rejected = false;
        try {
            static_cast<void>(parse(without));
        } catch (const shared::ValidationError&) {
            rejected = true;
        }

        const bool isRequired = std::ranges::find(required, name) != required.end();
        if (rejected != isRequired) {
            problems.push_back(name + (isRequired
                                           ? " is required in the schema but fromJson accepts a body without it"
                                           : " is optional in the schema but fromJson rejects a body without it"));
        }
    }

    return problems;
}

// Logs each problem (the test output shows which field is wrong) and returns true when there is none:
//   CHECK(noProblems(schemaProblems(TripDto::schema().json(), TripDto::toJson(trip))));
[[nodiscard]] inline bool noProblems(const std::vector<std::string>& problems) {
    for (const auto& problem : problems) {
        LOG_ERROR << problem;
    }

    return problems.empty();
}

} // namespace tripsplit::testsupport
