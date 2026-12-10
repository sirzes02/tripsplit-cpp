#pragma once

#include <concepts>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <json/value.h>

namespace tripsplit::api::openapi {

// A JSON Schema (as OpenAPI 3.1 uses it) for a request or response body, built in C++ so it lives next to the code it
// describes:
//   Schema::object("A trip")
//       .property("name", Schema::string("Name of the trip").minLength(1).maxLength(64))
//       .property("email", Schema::string("Email").nullable(), Presence::Optional)
class Schema {
public:
    enum class Presence : std::uint8_t { Required, Optional };

    [[nodiscard]] static Schema string(const std::string& description);
    // A whole number that fits in 64 bits (format int64)
    [[nodiscard]] static Schema integer(const std::string& description);
    // A number that may have decimals (format double); money is never one: it is an integer of cents
    [[nodiscard]] static Schema number(const std::string& description);
    [[nodiscard]] static Schema boolean(const std::string& description);
    [[nodiscard]] static Schema object(const std::string& description);
    [[nodiscard]] static Schema array(const Schema& items, const std::string& description);
    // An object used as a map: any key, every value of the given schema, such as totals by currency
    // {"COP": 120000, "USD": 50}
    [[nodiscard]] static Schema map(const Schema& values, const std::string& description);
    // A schema of components/schemas, by name: {"$ref": "#/components/schemas/<name>"}
    [[nodiscard]] static Schema ref(const std::string& componentName);

    Schema& format(const std::string& format);
    Schema& pattern(const std::string& pattern);
    Schema& minLength(std::int64_t length);
    Schema& maxLength(std::int64_t length);
    Schema& minimum(std::int64_t value);
    Schema& maximum(std::int64_t value);
    Schema& minItems(std::int64_t count);
    Schema& maxItems(std::int64_t count);
    Schema& oneOf(const std::vector<std::string>& values);
    Schema& example(const Json::Value& value);
    // The value may also be null: the type becomes [<type>, "null"]
    Schema& nullable();
    // Only for objects. A Required property must be in the body, although its value may be null if it is nullable.
    Schema& property(const std::string& name, const Schema& schema, Presence presence = Presence::Required);

    [[nodiscard]] const Json::Value& json() const { return json_; }

private:
    explicit Schema(Json::Value json) : json_(std::move(json)) {}

    Json::Value json_;
};

// A DTO that documents the body it writes: kSchemaName is its name in components/schemas, schema() describes what
// toJson writes. Operation::returns<Dto>() takes one.
template <typename Dto>
concept DocumentedDto = requires {
    { Dto::kSchemaName } -> std::convertible_to<std::string>;
    { Dto::schema() } -> std::same_as<Schema>;
};

// A DTO that also reads a request body: inputSchema() describes what fromJson reads, named <kSchemaName>Input.
// Operation::body<Dto>() takes one.
template <typename Dto>
concept DocumentedInputDto = DocumentedDto<Dto> && requires {
    { Dto::inputSchema() } -> std::same_as<Schema>;
};

} // namespace tripsplit::api::openapi
