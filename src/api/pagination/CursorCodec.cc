#include "api/pagination/CursorCodec.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <string_view>

#include <drogon/utils/Utilities.h>

#include "shared/time/DateFormat.h"

namespace tripsplit::api {

namespace {

constexpr char kSeparator = '|';

bool isBase64UrlCharacter(unsigned char character) {
    return std::isalnum(character) != 0 || character == '-' || character == '_';
}

} // namespace

std::string CursorCodec::encode(const shared::Cursor& cursor) {
    const std::string plain = shared::formatTimestamp(cursor.createdAt) + kSeparator + cursor.id;

    return drogon::utils::base64EncodeUnpadded(plain, true);
}

std::optional<shared::Cursor> CursorCodec::decode(std::string_view text) {
    if (text.empty() || !std::ranges::all_of(text, isBase64UrlCharacter)) {
        return std::nullopt;
    }

    const std::string plain = drogon::utils::base64Decode(text);
    const auto separator = plain.find(kSeparator);

    if (separator == std::string::npos || separator + 1 == plain.size()) {
        return std::nullopt;
    }

    const auto createdAt = shared::parseTimestamp(std::string_view(plain).substr(0, separator));

    if (!createdAt) {
        return std::nullopt;
    }

    return shared::Cursor{.createdAt = *createdAt, .id = plain.substr(separator + 1)};
}

} // namespace tripsplit::api
