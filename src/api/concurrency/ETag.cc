#include "api/concurrency/ETag.h"

#include <charconv>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

#include "shared/errors/ValidationError.h"
#include "shared/text/Text.h"

namespace tripsplit::api {

std::string ETag::format(std::int64_t version) {
    return "\"" + std::to_string(version) + "\"";
}

std::optional<std::int64_t> ETag::parseIfMatch(std::string_view header) {
    const auto value = shared::trim(header);

    if (value.empty() || value == "*") {
        return std::nullopt;
    }

    const std::string_view text(value);
    const auto invalid = [] {
        return shared::ValidationError("If-Match must be the ETag of a previous response, like \"3\"");
    };

    if (text.size() < 3 || text.front() != '"' || text.back() != '"') {
        throw invalid(); // also rejects weak tags (W/"3") and lists ("1", "2")
    }

    const auto digits = text.substr(1, text.size() - 2);
    std::int64_t version = 0;
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), version);

    if (error != std::errc{} || end != digits.data() + digits.size() || version < 1) {
        throw invalid();
    }

    return version;
}

std::optional<std::int64_t> ETag::expectedVersion(const drogon::HttpRequestPtr& request) {
    return parseIfMatch(request->getHeader("If-Match"));
}

void ETag::set(const drogon::HttpResponsePtr& response, std::int64_t version) {
    response->addHeader("ETag", format(version));
}

} // namespace tripsplit::api
