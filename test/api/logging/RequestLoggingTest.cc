#include "api/logging/RequestLogging.h"

#include <sstream>
#include <string>

#include <drogon/HttpRequest.h>
#include <drogon/drogon_test.h>
#include <json/reader.h>
#include <json/value.h>

namespace {

using tripsplit::api::formatRequestLog;
using tripsplit::api::isValidRequestId;
using tripsplit::api::kRequestIdHeader;
using tripsplit::api::requestIdOf;
using tripsplit::api::RequestLogEntry;
using tripsplit::api::resolveRequestId;

Json::Value parseLine(const std::string& line) {
    Json::Value value;
    const Json::CharReaderBuilder reader;
    std::string errors;
    std::istringstream stream(line);
    (void)Json::parseFromStream(reader, stream, &value, &errors);

    return value;
}

} // namespace

// isValidRequestId

DROGON_TEST(RequestIdAcceptsSafeCharacters) {
    CHECK(isValidRequestId("abc-123_X.y:z"));
    CHECK(isValidRequestId(std::string(128, 'a')));
}

DROGON_TEST(RequestIdRejectsEmptyLongOrUnsafeValues) {
    CHECK(!isValidRequestId(""));
    CHECK(!isValidRequestId(std::string(129, 'a')));
    CHECK(!isValidRequestId("has space"));
    CHECK(!isValidRequestId("line\nbreak"));
    CHECK(!isValidRequestId("quote\""));
}

// resolveRequestId

DROGON_TEST(ResolveRequestIdKeepsAValidIncomingId) {
    CHECK(resolveRequestId("client-id-1") == "client-id-1");
}

DROGON_TEST(ResolveRequestIdGeneratesANewIdWhenMissingOrInvalid) {
    const auto generated = resolveRequestId("");

    CHECK(isValidRequestId(generated));
    CHECK(resolveRequestId("bad id") != "bad id");
    CHECK(resolveRequestId("") != generated);
}

// requestIdOf

DROGON_TEST(RequestIdOfUsesTheHeaderAndStaysTheSame) {
    const auto request = drogon::HttpRequest::newHttpRequest();
    request->addHeader(kRequestIdHeader, "from-client");

    CHECK(requestIdOf(request) == "from-client");
    CHECK(requestIdOf(request) == "from-client");
}

DROGON_TEST(RequestIdOfGeneratesOneIdPerRequest) {
    const auto request = drogon::HttpRequest::newHttpRequest();
    const auto first = requestIdOf(request);

    CHECK(isValidRequestId(first));
    CHECK(requestIdOf(request) == first);
}

// formatRequestLog

DROGON_TEST(RequestLogIsOneJsonLine) {
    const RequestLogEntry entry{.time = "2026-12-08T10:00:00.000000Z",
                                .requestId = "abc",
                                .method = "GET",
                                .path = "/api/v1/trips",
                                .status = 200,
                                .durationMicros = 1500};
    const auto line = formatRequestLog(entry);
    const auto json = parseLine(line);

    CHECK(line.find('\n') == std::string::npos);
    CHECK(json["time"].asString() == "2026-12-08T10:00:00.000000Z");
    CHECK(json["requestId"].asString() == "abc");
    CHECK(json["method"].asString() == "GET");
    CHECK(json["path"].asString() == "/api/v1/trips");
    CHECK(json["status"].asInt() == 200);
    CHECK(json["durationMs"].asDouble() == 1.5);
}

DROGON_TEST(RequestLogEscapesUnsafePaths) {
    const RequestLogEntry entry{.path = "/a\"b\nc"};
    const auto line = formatRequestLog(entry);

    CHECK(line.find('\n') == std::string::npos);
    CHECK(parseLine(line)["path"].asString() == "/a\"b\nc");
}
