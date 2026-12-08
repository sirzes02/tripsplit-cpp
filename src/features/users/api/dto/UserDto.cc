#include "features/users/api/dto/UserDto.h"

#include <json/value.h>

#include "api/json/JsonFields.h"
#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::users {

NewUser UserDto::fromJson(const Json::Value& json) {
    api::requireObject(json);

    return NewUser{.name = api::requireString(json, "name"), .email = api::requireString(json, "email")};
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
