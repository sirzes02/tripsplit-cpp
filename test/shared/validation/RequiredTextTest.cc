#include "shared/validation/RequiredText.h"

#include <cstddef>
#include <string>

#include <drogon/drogon_test.h>

#include "shared/errors/ValidationError.h"

namespace {

using tripsplit::shared::requireText;
using tripsplit::shared::ValidationError;

// The message of the ValidationError thrown by requireText, or "" if it does not throw.
std::string requireTextError(const std::string& value, std::size_t maxLength) {
    try {
        requireText("name", value, maxLength);
    } catch (const ValidationError& error) {
        return error.what();
    }

    return "";
}

} // namespace

DROGON_TEST(RequiredTextAcceptsTextUpToMaxLength) {
    CHECK(requireTextError("Ana", 3).empty());
    CHECK(requireTextError("Bogotá", 6).empty()); // 6 characters, 7 bytes
}

DROGON_TEST(RequiredTextRejectsEmptyText) {
    CHECK(requireTextError("", 10) == "name is required");
}

DROGON_TEST(RequiredTextRejectsTooLongText) {
    CHECK(requireTextError("Ana María", 3) == "name must be at most 3 characters");
}
