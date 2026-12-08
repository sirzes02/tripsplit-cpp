#include "features/users/api/dto/UserDto.h"

#include <string>

#include <json/value.h>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "shared/errors/ValidationError.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::users {

namespace {

std::string requireString(const Json::Value& json, const std::string& field) {
    const Json::Value& value = json[field];

    if (!value.isString()) {
        throw shared::ValidationError(field + " must be a string");
    }

    return value.asString();
}

} // namespace

NewUser UserDto::fromJson(const Json::Value& json) {
    if (!json.isObject()) {
        throw shared::ValidationError("Body must be a JSON object");
    }

    return NewUser{.name = requireString(json, "name"), .email = requireString(json, "email")};
}

Json::Value UserDto::toJson(const User& user) {
    Json::Value json;
    json["id"] = user.id;
    json["name"] = user.name;
    json["email"] = user.email;
    json["createdAt"] = shared::formatTimestamp(user.createdAt);
    json["updatedAt"] = shared::formatTimestamp(user.updatedAt);
    json["version"] = static_cast<Json::Int64>(user.version);

    return json;
}

} // namespace tripsplit::users
