#include "api/idempotency/IdempotentRequests.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <exception>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include <drogon/utils/Utilities.h>

#include "api/ErrorResponses.h"
#include "shared/errors/ValidationError.h"

namespace tripsplit::api {

namespace {

constexpr std::size_t kMaxKeyLength = 255;

// Response headers that are saved and sent again on replays
constexpr std::array<std::string_view, 2> kReplayedHeaders{"ETag", "Location"};

bool isKeyCharacter(char character) {
    return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '-' || character == '_';
}

bool isSuccess(const drogon::HttpResponsePtr& response) {
    const auto status = static_cast<int>(response->statusCode());
    return status >= 200 && status < 300;
}

shared::StoredResponse toStoredResponse(const drogon::HttpResponsePtr& response) {
    shared::StoredResponse stored{
        .status = static_cast<int>(response->statusCode()),
        .contentType = response->contentTypeString(),
        .body = std::string(response->body()),
        .headers = {},
    };

    for (const auto name : kReplayedHeaders) {
        const auto& value = response->getHeader(std::string(name));
        if (!value.empty()) {
            stored.headers[std::string(name)] = value;
        }
    }

    return stored;
}

drogon::HttpResponsePtr fromStoredResponse(const shared::StoredResponse& stored) {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setStatusCode(static_cast<drogon::HttpStatusCode>(stored.status));
    response->setContentTypeString(stored.contentType);
    response->setBody(stored.body);

    for (const auto& [name, value] : stored.headers) {
        response->addHeader(name, value);
    }
    response->addHeader(kIdempotentReplayedHeader, "true");

    return response;
}

} // namespace

IdempotentRequests::IdempotentRequests(std::shared_ptr<shared::IdempotencyStore> store) : store_(std::move(store)) {}

drogon::Task<drogon::HttpResponsePtr> IdempotentRequests::handle(drogon::HttpRequestPtr request,
                                                                 Handler handler) const {
    const std::string key = request->getHeader(kIdempotencyKeyHeader);

    if (key.empty()) {
        co_return co_await handler();
    }

    if (!isValidKey(key)) {
        throw shared::ValidationError("Idempotency-Key must have 1 to 255 letters, digits, '-' or '_' (a UUID works)");
    }

    auto requestFingerprint = fingerprint(request);
    const bool reserved = co_await store_->reserve(key, requestFingerprint);

    if (!reserved) {
        co_return co_await replay(key, std::move(requestFingerprint));
    }

    // co_await is not allowed inside a catch block, so the error is kept and rethrown after releasing the key
    drogon::HttpResponsePtr response;
    std::exception_ptr failure;

    try {
        response = co_await handler();
    } catch (...) {
        failure = std::current_exception();
    }

    if (failure) {
        co_await store_->release(key); // the request did nothing: let the client retry with the same key
        std::rethrow_exception(failure);
    }

    if (isSuccess(response)) {
        co_await store_->complete(key, toStoredResponse(response));
    } else {
        co_await store_->release(key);
    }

    co_return response;
}

drogon::Task<drogon::HttpResponsePtr> IdempotentRequests::replay(std::string key,
                                                                 std::string requestFingerprint) const {
    const auto record = co_await store_->find(std::move(key));

    if (record && record->fingerprint != requestFingerprint) {
        co_return makeErrorResponse(drogon::k422UnprocessableEntity, "idempotency_key_reused",
                                    "this Idempotency-Key was already used for a different request");
    }

    // No response yet: the first request is still running (or failed and released the key just now)
    if (!record || !record->response) {
        co_return makeErrorResponse(drogon::k409Conflict, "request_in_progress",
                                    "a request with this Idempotency-Key is still running: retry later");
    }

    co_return fromStoredResponse(*record->response);
}

bool IdempotentRequests::isValidKey(std::string_view key) {
    return !key.empty() && key.size() <= kMaxKeyLength && std::ranges::all_of(key, isKeyCharacter);
}

std::string IdempotentRequests::fingerprint(const drogon::HttpRequestPtr& request) {
    std::string content = request->methodString();
    content += ' ';
    content += request->path();
    content += '\n';
    content += request->body();

    return drogon::utils::getSha256(content);
}

} // namespace tripsplit::api
