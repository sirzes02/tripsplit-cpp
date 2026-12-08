#include "features/users/domain/validators/UserValidator.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

#include "features/users/domain/models/NewUser.h"
#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"

namespace tripsplit::users {

namespace {

std::string toLowerAscii(std::string text) {
    std::ranges::transform(text, text.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return text;
}

// Deliberately simple: one '@' with text before it, and a domain with a dot that is neither first nor last.
// The only real proof that an address exists is sending it a message, which is out of scope for now.
bool looksLikeEmail(std::string_view email) {
    const auto at = email.find('@');

    if (at == std::string_view::npos || at == 0 || email.find('@', at + 1) != std::string_view::npos) {
        return false;
    }

    const auto domain = email.substr(at + 1);
    const auto dot = domain.find('.');

    if (dot == std::string_view::npos || dot == 0 || domain.back() == '.') {
        return false;
    }

    return std::ranges::none_of(email, [](unsigned char character) { return std::isspace(character) != 0; });
}

} // namespace

NewUser UserValidator::validate(NewUser user) {
    user.name = shared::trim(user.name);
    user.email = toLowerAscii(shared::trim(user.email));

    if (user.name.empty()) {
        throw shared::ValidationError("name is required");
    }

    if (shared::characterCount(user.name) > kMaxNameLength) {
        throw shared::ValidationError("name must be at most " + std::to_string(kMaxNameLength) + " characters");
    }

    if (user.email.empty()) {
        throw shared::ValidationError("email is required");
    }

    if (user.email.size() > kMaxEmailLength) {
        throw shared::ValidationError("email must be at most " + std::to_string(kMaxEmailLength) + " characters");
    }

    if (!looksLikeEmail(user.email)) {
        throw shared::ValidationError("email must be a valid email address");
    }

    return user;
}

} // namespace tripsplit::users
