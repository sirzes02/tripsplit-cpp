#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "shared/pagination/Cursor.h"

namespace tripsplit::api {

// Turns a Cursor into the "cursor" string clients send back, and back again.
// The format (base64url of "<createdAt>|<id>") is an implementation detail: clients must treat it as opaque.
struct CursorCodec {
    [[nodiscard]] static std::string encode(const shared::Cursor& cursor);
    // std::nullopt when the text is not a cursor produced by encode().
    [[nodiscard]] static std::optional<shared::Cursor> decode(std::string_view text);
};

} // namespace tripsplit::api
