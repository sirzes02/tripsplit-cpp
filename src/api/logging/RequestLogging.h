#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include <drogon/HttpRequest.h>

namespace tripsplit::api {

inline constexpr auto kRequestIdHeader = "X-Request-Id";

// One access log line: written as a single JSON object per request.
struct RequestLogEntry {
    std::string time;
    std::string requestId;
    std::string method;
    std::string path;
    int status = 0;
    std::int64_t durationMicros = 0;
};

// Request ids sent by clients are kept only if they are short and use safe characters (letters, digits, . _ : -).
[[nodiscard]] bool isValidRequestId(std::string_view requestId);

// Returns the client's id when it is valid, otherwise a new random one.
[[nodiscard]] std::string resolveRequestId(std::string_view incoming);

// The id of this request: resolved once from the X-Request-Id header and stored in the request attributes.
[[nodiscard]] std::string requestIdOf(const drogon::HttpRequestPtr& request);

// Formats the entry as a one-line JSON object, without a trailing newline.
[[nodiscard]] std::string formatRequestLog(const RequestLogEntry& entry);

// Adds the X-Request-Id header to every response and logs one JSON line per request (INFO level).
// Call once at startup, before drogon::app().run().
void registerRequestLogging();

} // namespace tripsplit::api
