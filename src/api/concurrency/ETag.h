#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

namespace tripsplit::api {

// Entity tags for optimistic concurrency (docs/adr/0008-optimistic-concurrency.md). A resource's ETag is its version
// in quotes ("3"); clients send it back in If-Match so a write fails (412) if someone changed the resource first.
struct ETag {
    [[nodiscard]] static std::string format(std::int64_t version);

    // The version in an If-Match value: nullopt when there is no condition (empty or "*").
    // Throws ValidationError when it is not a single strong ETag from this server, like "3".
    [[nodiscard]] static std::optional<std::int64_t> parseIfMatch(std::string_view header);

    // parseIfMatch on the request's If-Match header.
    [[nodiscard]] static std::optional<std::int64_t> expectedVersion(const drogon::HttpRequestPtr& request);

    // Sets the ETag header of a response.
    static void set(const drogon::HttpResponsePtr& response, std::int64_t version);
};

} // namespace tripsplit::api
