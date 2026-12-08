#pragma once

#include "Users.h"
#include "features/users/domain/models/User.h"

namespace tripsplit::users {

struct UserMapper {
    [[nodiscard]] static User toDomain(const drogon_model::sqlite3::Users& model);
    [[nodiscard]] static drogon_model::sqlite3::Users toModel(const User& user);
};

} // namespace tripsplit::users
