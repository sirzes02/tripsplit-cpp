#include "api/pagination/CursorCodec.h"

#include <chrono>
#include <string>

#include <drogon/drogon_test.h>
#include <drogon/utils/Utilities.h>

namespace {

using tripsplit::api::CursorCodec;
using tripsplit::shared::Cursor;

Cursor makeCursor() {
    return Cursor{.createdAt = std::chrono::sys_days{std::chrono::year{2026} / 12 / 8} + std::chrono::hours{7},
                  .id = "6b2f0c1e9d8a4b7c"};
}

} // namespace

// encode / decode

DROGON_TEST(CursorCodecRoundTrips) {
    const auto decoded = CursorCodec::decode(CursorCodec::encode(makeCursor()));

    REQUIRE(decoded.has_value());
    CHECK(*decoded == makeCursor());
}

DROGON_TEST(CursorCodecProducesUrlSafeText) {
    const auto encoded = CursorCodec::encode(makeCursor());

    CHECK(encoded.find_first_of("+/=") == std::string::npos);
}

DROGON_TEST(CursorCodecRejectsMalformedText) {
    CHECK(!CursorCodec::decode("").has_value());
    CHECK(!CursorCodec::decode("not a cursor!").has_value());
    CHECK(!CursorCodec::decode("abc").has_value());
}

DROGON_TEST(CursorCodecRejectsValidBase64WithWrongContent) {
    const auto noSeparator = drogon::utils::base64EncodeUnpadded("2026-12-08T07:00:00Z", true);
    const auto badTimestamp = drogon::utils::base64EncodeUnpadded("yesterday|trip-1", true);
    const auto missingId = drogon::utils::base64EncodeUnpadded("2026-12-08T07:00:00Z|", true);

    CHECK(!CursorCodec::decode(noSeparator).has_value());
    CHECK(!CursorCodec::decode(badTimestamp).has_value());
    CHECK(!CursorCodec::decode(missingId).has_value());
}
