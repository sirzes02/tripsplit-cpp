#include "api/openapi/Schema.h"

#include <utility>

namespace tripsplit::api::openapi {

namespace {

Json::Value typed(const std::string& type, const std::string& description) {
    Json::Value json;
    json["type"] = type;

    if (!description.empty()) {
        json["description"] = description;
    }

    return json;
}

Json::Value toJson(std::int64_t value) {
    return {static_cast<Json::Int64>(value)};
}

} // namespace

Schema Schema::string(const std::string& description) {
    return Schema(typed("string", description));
}

Schema Schema::integer(const std::string& description) {
    Schema schema(typed("integer", description));
    schema.json_["format"] = "int64";

    return schema;
}

Schema Schema::number(const std::string& description) {
    Schema schema(typed("number", description));
    schema.json_["format"] = "double";

    return schema;
}

Schema Schema::boolean(const std::string& description) {
    return Schema(typed("boolean", description));
}

Schema Schema::map(const Schema& values, const std::string& description) {
    Schema schema(typed("object", description));
    schema.json_["additionalProperties"] = values.json();

    return schema;
}

Schema Schema::object(const std::string& description) {
    Schema schema(typed("object", description));
    schema.json_["properties"] = Json::Value(Json::objectValue);
    schema.json_["required"] = Json::Value(Json::arrayValue);

    return schema;
}

Schema Schema::array(const Schema& items, const std::string& description) {
    Schema schema(typed("array", description));
    schema.json_["items"] = items.json();

    return schema;
}

Schema Schema::ref(const std::string& componentName) {
    Json::Value json;
    json["$ref"] = "#/components/schemas/" + componentName;

    return Schema(std::move(json));
}

Schema& Schema::format(const std::string& format) {
    json_["format"] = format;
    return *this;
}

Schema& Schema::pattern(const std::string& pattern) {
    json_["pattern"] = pattern;
    return *this;
}

Schema& Schema::minLength(std::int64_t length) {
    json_["minLength"] = toJson(length);
    return *this;
}

Schema& Schema::maxLength(std::int64_t length) {
    json_["maxLength"] = toJson(length);
    return *this;
}

Schema& Schema::minimum(std::int64_t value) {
    json_["minimum"] = toJson(value);
    return *this;
}

Schema& Schema::maximum(std::int64_t value) {
    json_["maximum"] = toJson(value);
    return *this;
}

Schema& Schema::minItems(std::int64_t count) {
    json_["minItems"] = toJson(count);
    return *this;
}

Schema& Schema::maxItems(std::int64_t count) {
    json_["maxItems"] = toJson(count);
    return *this;
}

Schema& Schema::oneOf(const std::vector<std::string>& values) {
    Json::Value list(Json::arrayValue);

    for (const auto& value : values) {
        list.append(value);
    }

    json_["enum"] = list;
    return *this;
}

Schema& Schema::example(const Json::Value& value) {
    json_["example"] = value;
    return *this;
}

Schema& Schema::nullable() {
    Json::Value types(Json::arrayValue);
    types.append(json_["type"]);
    types.append("null");
    json_["type"] = types;

    return *this;
}

Schema& Schema::property(const std::string& name, const Schema& schema, Presence presence) {
    json_["properties"][name] = schema.json();

    if (presence == Presence::Required) {
        json_["required"].append(name);
    }

    return *this;
}

} // namespace tripsplit::api::openapi
