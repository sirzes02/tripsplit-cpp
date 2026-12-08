#pragma once

#include <json/value.h>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"

namespace tripsplit::users {

// Request and response bodies of the users API. Lists use api::PageJson with toJson(User) for each item.
struct UserDto {
    [[nodiscard]] static NewUser fromJson(const Json::Value& json);
    [[nodiscard]] static Json::Value toJson(const User& user);
};

} // namespace tripsplit::users
