#include "features/users/data/mappers/UserMapper.h"

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "features/users/domain/models/User.h"
#include "shared/time/DateFormat.h"
#include <Users.h>

namespace tripsplit::users {

namespace {

std::chrono::sys_seconds requireTimestamp(const std::string& text) {
    const auto timestamp = shared::parseTimestamp(text);

    if (!timestamp) {
        throw std::runtime_error("Invalid timestamp stored in users: " + text);
    }

    return *timestamp;
}

} // namespace

User UserMapper::toDomain(const drogon_model::sqlite3::Users& model) {
    return User{.id = model.getValueOfId(),
                .name = model.getValueOfName(),
                .email = model.getValueOfEmail(),
                .createdAt = requireTimestamp(model.getValueOfCreatedAt()),
                .updatedAt = requireTimestamp(model.getValueOfUpdatedAt()),
                .version = static_cast<std::int64_t>(model.getValueOfVersion())};
}

drogon_model::sqlite3::Users UserMapper::toModel(const User& user) {
    drogon_model::sqlite3::Users model;
    model.setId(user.id);
    model.setName(user.name);
    model.setEmail(user.email);
    model.setCreatedAt(shared::formatTimestamp(user.createdAt));
    model.setUpdatedAt(shared::formatTimestamp(user.updatedAt));

    // The generated column type depends on drogon_ctl's mapping of INTEGER; convert to whatever it is
    using StoredVersion = std::remove_cvref_t<decltype(model.getValueOfVersion())>;
    model.setVersion(static_cast<StoredVersion>(user.version));

    return model;
}

} // namespace tripsplit::users
