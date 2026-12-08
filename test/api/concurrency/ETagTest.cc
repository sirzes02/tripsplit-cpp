#include "api/concurrency/ETag.h"

#include <drogon/drogon_test.h>

#include "shared/errors/ValidationError.h"

namespace {

using tripsplit::api::ETag;
using tripsplit::shared::ValidationError;

} // namespace

// format

DROGON_TEST(ETagFormatsVersionInQuotes) {
    CHECK(ETag::format(1) == "\"1\"");
    CHECK(ETag::format(42) == "\"42\"");
}

// parseIfMatch

DROGON_TEST(ETagParsesVersionFromIfMatch) {
    CHECK(ETag::parseIfMatch("\"3\"") == 3);
    CHECK(ETag::parseIfMatch("  \"12\" ") == 12);
}

DROGON_TEST(ETagRoundTrips) {
    CHECK(ETag::parseIfMatch(ETag::format(7)) == 7);
}

DROGON_TEST(ETagTreatsMissingOrWildcardIfMatchAsNoCondition) {
    CHECK(!ETag::parseIfMatch("").has_value());
    CHECK(!ETag::parseIfMatch("*").has_value());
}

DROGON_TEST(ETagRejectsMalformedIfMatch) {
    CHECK_THROWS_AS((void)ETag::parseIfMatch("3"), ValidationError);
    CHECK_THROWS_AS((void)ETag::parseIfMatch("\"\""), ValidationError);
    CHECK_THROWS_AS((void)ETag::parseIfMatch("\"abc\""), ValidationError);
    CHECK_THROWS_AS((void)ETag::parseIfMatch("\"0\""), ValidationError);
    CHECK_THROWS_AS((void)ETag::parseIfMatch("\"-1\""), ValidationError);
    CHECK_THROWS_AS((void)ETag::parseIfMatch("W/\"3\""), ValidationError);
    CHECK_THROWS_AS((void)ETag::parseIfMatch("\"1\", \"2\""), ValidationError);
}
