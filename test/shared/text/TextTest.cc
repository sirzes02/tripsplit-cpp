#include "shared/text/Text.h"

#include <drogon/drogon_test.h>

namespace {

using tripsplit::shared::characterCount;
using tripsplit::shared::trim;

} // namespace

// trim

DROGON_TEST(TrimRemovesSurroundingWhitespace) {
    CHECK(trim("  Beach trip \t\n") == "Beach trip");
}

DROGON_TEST(TrimKeepsInnerWhitespace) {
    CHECK(trim("Santa  Marta") == "Santa  Marta");
}

DROGON_TEST(TrimReturnsEmptyForBlankText) {
    CHECK(trim("   ").empty());
    CHECK(trim("").empty());
}

// characterCount

DROGON_TEST(CharacterCountCountsAsciiCharacters) {
    CHECK(characterCount("Cartagena") == 9);
}

DROGON_TEST(CharacterCountCountsMultiByteCharactersOnce) {
    CHECK(characterCount("Bogotá") == 6); // "á" takes 2 bytes
    CHECK(characterCount("🌴") == 1);     // takes 4 bytes
}
