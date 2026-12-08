#pragma once

#include <map>
#include <optional>
#include <string>

#include <drogon/utils/coroutine.h>

namespace tripsplit::shared {

// A response saved for an idempotency key, to send again on retries.
struct StoredResponse {
    int status = 0;
    std::string contentType;
    std::string body;
    std::map<std::string, std::string> headers;
};

struct IdempotencyRecord {
    std::string fingerprint;
    std::optional<StoredResponse> response; // nullopt while the first request is still running
};

// Remembers which requests ran for each Idempotency-Key (see api::IdempotentRequests).
class IdempotencyStore {
public:
    virtual ~IdempotencyStore() = default;

    // Claims the key for a new request: false if it already exists (running or finished). Forgets expired keys.
    virtual drogon::Task<bool> reserve(std::string key, std::string fingerprint) = 0;
    virtual drogon::Task<std::optional<IdempotencyRecord>> find(std::string key) = 0;
    // Saves the response of the request that reserved the key.
    virtual drogon::Task<> complete(std::string key, StoredResponse response) = 0;
    // Forgets the key, so the client can retry: used when the request failed.
    virtual drogon::Task<> release(std::string key) = 0;
};

} // namespace tripsplit::shared
