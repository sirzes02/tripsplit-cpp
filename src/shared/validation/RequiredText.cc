#include "shared/validation/RequiredText.h"

#include <cstddef>
#include <string>

#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"

namespace tripsplit::shared {

void requireText(const std::string& field, const std::string& value, std::size_t maxLength) {
    if (value.empty()) {
        throw ValidationError(field + " is required");
    }

    if (characterCount(value) > maxLength) {
        throw ValidationError(field + " must be at most " + std::to_string(maxLength) + " characters");
    }
}

} // namespace tripsplit::shared
