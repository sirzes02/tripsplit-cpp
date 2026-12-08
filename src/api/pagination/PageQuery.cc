#include "api/pagination/PageQuery.h"

#include <charconv>
#include <optional>
#include <string>
#include <system_error>

#include "api/pagination/CursorCodec.h"
#include "shared/errors/ValidationError.h"
#include "shared/pagination/Cursor.h"

namespace tripsplit::api {

namespace {

// An empty value means the parameter was not sent.
std::optional<int> parseLimit(const std::string& value) {
    if (value.empty()) {
        return std::nullopt;
    }

    int limit = 0;
    const char* end = value.data() + value.size();
    const auto [ptr, error] = std::from_chars(value.data(), end, limit);

    if (error != std::errc{} || ptr != end) {
        throw shared::ValidationError("limit must be an integer");
    }

    return limit;
}

std::optional<shared::Cursor> parseCursor(const std::string& value) {
    if (value.empty()) {
        return std::nullopt;
    }

    auto cursor = CursorCodec::decode(value);

    if (!cursor) {
        throw shared::ValidationError("cursor is invalid: use the nextCursor of a previous response");
    }

    return cursor;
}

} // namespace

shared::PageRequest PageQuery::fromRequest(const drogon::HttpRequestPtr& request) {
    return shared::PageRequest{
        .limit = parseLimit(request->getParameter("limit")),
        .after = parseCursor(request->getParameter("cursor")),
    };
}

} // namespace tripsplit::api
