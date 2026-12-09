#include "shared/text/Text.h"

#include <drogon/drogon_test.h>

namespace {

using tripsplit::shared::characterCount;
using tripsplit::shared::toLowerAscii;
using tripsplit::shared::toUpperAscii;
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

// toLowerAscii, toUpperAscii

DROGON_TEST(ToLowerAsciiLowersAsciiLetters) {
    CHECK(toLowerAscii("Ana@Example.COM") == "ana@example.com");
}

DROGON_TEST(ToUpperAsciiRaisesAsciiLetters) {
    CHECK(toUpperAscii("cop") == "COP");
}

DROGON_TEST(AsciiCaseLeavesOtherBytesAlone) {
    CHECK(toLowerAscii("BOGOTÁ 2027") == "bogotÁ 2027");
    CHECK(toUpperAscii("bogotá-1") == "BOGOTá-1");
}

// characterCount

DROGON_TEST(CharacterCountCountsAsciiCharacters) {
    CHECK(characterCount("Cartagena") == 9);
}

DROGON_TEST(CharacterCountCountsMultiByteCharactersOnce) {
    CHECK(characterCount("Bogotá") == 6); // "á" takes 2 bytes
    CHECK(characterCount("🌴") == 1);     // takes 4 bytes
}
