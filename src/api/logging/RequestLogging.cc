#include "api/logging/RequestLogging.h"

#include <algorithm>
#include <cctype>

#include <drogon/HttpAppFramework.h>
#include <drogon/utils/Utilities.h>
#include <json/value.h>
#include <json/writer.h>
#include <trantor/utils/Date.h>
#include <trantor/utils/Logger.h>

namespace tripsplit::api {

namespace {

constexpr std::size_t kMaxRequestIdLength = 128;
constexpr auto kRequestIdAttribute = "requestId";

bool isRequestIdCharacter(char character) {
    return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '.' || character == '_' ||
           character == ':' || character == '-';
}

// The real time, not shared::Clock: the log records when the request really ended and how long it took, measured
// against Drogon's own request->creationDate() (see AGENTS.md).
std::string currentTime() {
    return trantor::Date::now().toCustomFormattedString("%Y-%m-%dT%H:%M:%S", true) + "Z";
}

} // namespace

bool isValidRequestId(std::string_view requestId) {
    return !requestId.empty() && requestId.size() <= kMaxRequestIdLength &&
           std::ranges::all_of(requestId, isRequestIdCharacter);
}

std::string resolveRequestId(std::string_view incoming) {
    if (isValidRequestId(incoming)) {
        return std::string(incoming);
    }

    return drogon::utils::getUuid();
}

std::string requestIdOf(const drogon::HttpRequestPtr& request) {
    const auto& attributes = request->attributes();
    if (attributes->find(kRequestIdAttribute)) {
        return attributes->get<std::string>(kRequestIdAttribute);
    }

    auto requestId = resolveRequestId(request->getHeader(kRequestIdHeader));
    attributes->insert(kRequestIdAttribute, requestId);

    return requestId;
}

std::string formatRequestLog(const RequestLogEntry& entry) {
    Json::Value line;
    line["time"] = entry.time;
    line["requestId"] = entry.requestId;
    line["method"] = entry.method;
    line["path"] = entry.path;
    line["status"] = entry.status;
    line["durationMs"] = static_cast<double>(entry.durationMicros) / 1000.0;

    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["precision"] = 3;
    writer["precisionType"] = "decimal";

    return Json::writeString(writer, line);
}

void registerRequestLogging() {
    drogon::app().registerPreSendingAdvice(
        [](const drogon::HttpRequestPtr& request, const drogon::HttpResponsePtr& response) {
            const auto requestId = requestIdOf(request);
            response->addHeader(kRequestIdHeader, requestId);

            if (trantor::Logger::logLevel() > trantor::Logger::kInfo) {
                return;
            }

            const RequestLogEntry entry{
                .time = currentTime(),
                .requestId = requestId,
                .method = request->methodString(),
                .path = request->path(),
                .status = static_cast<int>(response->statusCode()),
                .durationMicros = std::max<std::int64_t>(0, trantor::Date::now().microSecondsSinceEpoch() -
                                                                request->creationDate().microSecondsSinceEpoch()),
            };
            LOG_RAW << formatRequestLog(entry) << '\n';
        });
}

} // namespace tripsplit::api
