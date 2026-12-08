#pragma once

#include <cstddef>

#include "features/users/domain/models/NewUser.h"

namespace tripsplit::users {

struct UserValidator {
    static constexpr std::size_t kMaxNameLength = 64;   // characteres, no bytes
    static constexpr std::size_t kMaxEmailLength = 254; // longest address SMTP accepts (RFC 5321)

    // Returns the user ready to store: name trimmed, email trimmed and in lowercase.
    // Throws shared::ValidationError when the user breaks a business rule.
    [[nodiscard]] static NewUser validate(NewUser user);
};

} // namespace tripsplit::users
