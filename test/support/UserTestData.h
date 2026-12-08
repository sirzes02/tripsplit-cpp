#pragma once

#include <utility>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"

namespace tripsplit::users::testdata {

inline NewUser makeNewUser(std::string email = "ana@example.com") {
    return NewUser{.name = "Ana", .email = std::move(email)};
}

inline User makeUser(std::string id, std::string email = "ana@example.com") {
    return User{
        .id = std::move(id),
        .name = "Ana",
        .email = std::move(email),
        .createdAt = {},
        .updatedAt = {},
        .version = 1,
    };
}

} // namespace tripsplit::users::testdata
