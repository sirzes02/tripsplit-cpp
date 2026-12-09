#include "api/idempotency/IdempotentRequests.h"

#include <memory>
#include <stdexcept>
#include <string>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>
#include <json/value.h>

#include "mocks/IdempotencyStoreSpy.h"
#include "shared/errors/ValidationError.h"

namespace {

using tripsplit::api::IdempotentRequests;
using tripsplit::shared::IdempotencyRecord;
using tripsplit::shared::IdempotencyStoreSpy;
using tripsplit::shared::ValidationError;

drogon::HttpRequestPtr makeRequest(const std::string& key, const std::string& body = R"({"name":"Beach"})") {
    auto request = drogon::HttpRequest::newHttpRequest();
    request->setMethod(drogon::Post);
    request->setPath("/api/v1/trips");
    request->setBody(body);
    if (!key.empty()) {
        request->addHeader("Idempotency-Key", key);
    }

    return request;
}

// Answers like POST /api/v1/trips (201, JSON, ETag) and counts the calls. A coroutine of its own: its parameters
// live in its frame, which a coroutine lambda's captures would not.
drogon::Task<drogon::HttpResponsePtr> respondCounting(std::shared_ptr<int> counter,
                                                      drogon::HttpStatusCode responseStatus) {
    ++*counter;
    Json::Value body;
    body["id"] = "trip-" + std::to_string(*counter);
    auto response = drogon::HttpResponse::newHttpJsonResponse(body);
    response->setStatusCode(responseStatus);
    response->addHeader("ETag", "\"1\"");
    co_return response;
}

// A handler that counts its calls
struct CountingHandler {
    std::shared_ptr<int> calls = std::make_shared<int>(0);
    drogon::HttpStatusCode status = drogon::k201Created;

    IdempotentRequests::Handler handler() const {
        return [counter = calls, responseStatus = status] { return respondCounting(counter, responseStatus); };
    }
};

struct Sut {
    std::shared_ptr<IdempotencyStoreSpy> store = std::make_shared<IdempotencyStoreSpy>();
    IdempotentRequests requests{store};
};

drogon::HttpResponsePtr run(const Sut& sut, const drogon::HttpRequestPtr& request,
                            const IdempotentRequests::Handler& handler) {
    return drogon::sync_wait(sut.requests.handle(request, handler));
}

} // namespace

// handle

DROGON_TEST(IdempotentRequestsRunsHandlerWithoutKey) {
    const Sut sut;
    const CountingHandler handler;

    (void)run(sut, makeRequest(""), handler.handler());
    (void)run(sut, makeRequest(""), handler.handler());

    CHECK(*handler.calls == 2);
    CHECK(sut.store->reserveCallCount == 0);
}

DROGON_TEST(IdempotentRequestsReplaysFirstResponseForSameKeyAndRequest) {
    const Sut sut;
    const CountingHandler handler;

    const auto first = run(sut, makeRequest("key-1"), handler.handler());
    const auto retry = run(sut, makeRequest("key-1"), handler.handler());

    CHECK(*handler.calls == 1);
    CHECK(retry->statusCode() == drogon::k201Created);
    CHECK(retry->body() == first->body());
    CHECK(retry->getHeader("ETag") == "\"1\"");
    CHECK(retry->getHeader("Idempotent-Replayed") == "true");
    CHECK(first->getHeader("Idempotent-Replayed").empty());
}

DROGON_TEST(IdempotentRequestsRunsAgainForDifferentKeys) {
    const Sut sut;
    const CountingHandler handler;

    (void)run(sut, makeRequest("key-1"), handler.handler());
    (void)run(sut, makeRequest("key-2"), handler.handler());

    CHECK(*handler.calls == 2);
}

DROGON_TEST(IdempotentRequestsRejectsKeyReusedForDifferentRequest) {
    const Sut sut;
    const CountingHandler handler;

    (void)run(sut, makeRequest("key-1"), handler.handler());
    const auto response = run(sut, makeRequest("key-1", R"({"name":"Mountains"})"), handler.handler());

    CHECK(response->statusCode() == drogon::k422UnprocessableEntity);
    CHECK(*handler.calls == 1);
}

DROGON_TEST(IdempotentRequestsAnswersConflictWhileFirstRequestRuns) {
    const Sut sut;
    const CountingHandler handler;
    const auto request = makeRequest("key-1");
    sut.store->records["key-1"] =
        IdempotencyRecord{.fingerprint = IdempotentRequests::fingerprint(request), .response = std::nullopt};

    const auto response = run(sut, request, handler.handler());

    CHECK(response->statusCode() == drogon::k409Conflict);
    CHECK(*handler.calls == 0);
}

DROGON_TEST(IdempotentRequestsReleasesKeyWhenHandlerThrows) {
    const Sut sut;
    const IdempotentRequests::Handler failing = []() -> drogon::Task<drogon::HttpResponsePtr> {
        throw std::runtime_error("database is down");
        co_return nullptr;
    };

    CHECK_THROWS_AS(run(sut, makeRequest("key-1"), failing), std::runtime_error);
    CHECK(sut.store->records.empty());
    CHECK(sut.store->releaseCallCount == 1);
}

DROGON_TEST(IdempotentRequestsDoesNotSaveErrorResponses) {
    const Sut sut;
    CountingHandler handler;
    handler.status = drogon::k400BadRequest;

    (void)run(sut, makeRequest("key-1"), handler.handler());
    (void)run(sut, makeRequest("key-1"), handler.handler());

    CHECK(*handler.calls == 2);
    CHECK(sut.store->records.empty());
}

DROGON_TEST(IdempotentRequestsRejectsInvalidKey) {
    const Sut sut;
    const CountingHandler handler;

    CHECK_THROWS_AS(run(sut, makeRequest("has spaces"), handler.handler()), ValidationError);
    CHECK(*handler.calls == 0);
}

// isValidKey

DROGON_TEST(IdempotencyKeyAcceptsUuidsAndSafeCharacters) {
    CHECK(IdempotentRequests::isValidKey("6f1c2a9e-3b4d-4c5e-8f7a-1b2c3d4e5f60"));
    CHECK(IdempotentRequests::isValidKey("retry_1"));
    CHECK(IdempotentRequests::isValidKey(std::string(255, 'a')));
}

DROGON_TEST(IdempotencyKeyRejectsEmptyLongOrUnsafeValues) {
    CHECK(!IdempotentRequests::isValidKey(""));
    CHECK(!IdempotentRequests::isValidKey(std::string(256, 'a')));
    CHECK(!IdempotentRequests::isValidKey("a b"));
    CHECK(!IdempotentRequests::isValidKey("a/b"));
}

// fingerprint

DROGON_TEST(IdempotencyFingerprintDependsOnBody) {
    CHECK(IdempotentRequests::fingerprint(makeRequest("k")) == IdempotentRequests::fingerprint(makeRequest("other")));
    CHECK(IdempotentRequests::fingerprint(makeRequest("k")) !=
          IdempotentRequests::fingerprint(makeRequest("k", R"({"name":"Mountains"})")));
}
