#include "features/participants/domain/validators/ParticipantValidator.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "features/participants/domain/models/NewParticipant.h"
#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"
#include "shared/validation/RequiredText.h"

namespace tripsplit::participants {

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

// The email ready to store, or nullopt when there is none: a blank email means the same as no email.
std::optional<std::string> validateEmail(const std::optional<std::string>& email) {
    if (!email) {
        return std::nullopt;
    }

    std::string normalized = toLowerAscii(shared::trim(*email));

    if (normalized.empty()) {
        return std::nullopt;
    }

    if (normalized.size() > ParticipantValidator::kMaxEmailLength) {
        throw shared::ValidationError("email must be at most " +
                                      std::to_string(ParticipantValidator::kMaxEmailLength) + " characters");
    }

    if (!looksLikeEmail(normalized)) {
        throw shared::ValidationError("email must be a valid email address");
    }

    return normalized;
}

} // namespace

NewParticipant ParticipantValidator::validate(NewParticipant participant) {
    participant.name = shared::trim(participant.name);
    shared::requireText("name", participant.name, kMaxNameLength);

    participant.email = validateEmail(participant.email);

    return participant;
}

} // namespace tripsplit::participants
