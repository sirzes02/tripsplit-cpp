#include "shared/ids/UuidV7Generator.h"

#include <set>
#include <string>

#include <drogon/drogon_test.h>

namespace {

using tripsplit::shared::UuidV7Generator;

} // namespace

DROGON_TEST(UuidV7GeneratorFormatsTheRfcExample) {
    // RFC 9562, appendix A.6: 017F22E2-79B0-7CC3-98C4-DC0C0C07398F
    CHECK(UuidV7Generator::format(0x017F22E279B0, 0xCC3, 0x18C4DC0C0C07398F) == "017f22e2-79b0-7cc3-98c4-dc0c0c07398f");
}

DROGON_TEST(UuidV7GeneratorSetsVersionAndVariant) {
    UuidV7Generator generator;
    const auto id = generator.newId();

    REQUIRE(id.size() == 36);
    CHECK(id[8] == '-');
    CHECK(id[13] == '-');
    CHECK(id[14] == '7');
    CHECK(std::string("89ab").find(id[19]) != std::string::npos);
}

DROGON_TEST(UuidV7GeneratorIdsGrowInCreationOrder) {
    UuidV7Generator generator;
    std::set<std::string> seen;
    std::string previous = generator.newId();

    // Many of these share a millisecond: the counter keeps them in order
    for (int index = 0; index < 5000; ++index) {
        const auto id = generator.newId();
        CHECK(id > previous);
        seen.insert(id);
        previous = id;
    }

    CHECK(seen.size() == 5000);
}
