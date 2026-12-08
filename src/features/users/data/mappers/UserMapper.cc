#include "features/users/data/mappers/UserMapper.h"

#include "Users.h"
#include "features/users/domain/models/User.h"
#include "shared/db/StoredValues.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::users {

namespace {

constexpr auto kTable = "users";

} // namespace

User UserMapper::toDomain(const drogon_model::sqlite3::Users& model) {
    return User{.id = model.getValueOfId(),
                .name = model.getValueOfName(),
                .email = model.getValueOfEmail(),
                .createdAt = shared::parseStoredTimestamp(model.getValueOfCreatedAt(), kTable),
                .updatedAt = shared::parseStoredTimestamp(model.getValueOfUpdatedAt(), kTable),
                .version = model.getValueOfVersion()};
}

drogon_model::sqlite3::Users UserMapper::toModel(const User& user) {
    drogon_model::sqlite3::Users model;
    model.setId(user.id);
    model.setName(user.name);
    model.setEmail(user.email);
    model.setCreatedAt(shared::formatTimestamp(user.createdAt));
    model.setUpdatedAt(shared::formatTimestamp(user.updatedAt));
    model.setVersion(user.version);

    return model;
}

} // namespace tripsplit::users
