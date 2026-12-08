#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/utils/coroutine.h>

#include "shared/idempotency/IdempotencyStore.h"

namespace tripsplit::api {

inline constexpr auto kIdempotencyKeyHeader = "Idempotency-Key";
inline constexpr auto kIdempotentReplayedHeader = "Idempotent-Replayed";

// Makes a POST safe to retry (docs/adr/0009-idempotency-keys.md). With an Idempotency-Key header:
//   - first request: runs the handler; a 2xx response is saved under the key
//   - retry with the same key and request: gets the saved response again (Idempotent-Replayed: true)
//   - same key, different request: 422 idempotency_key_reused
//   - same key while the first request is still running: 409 request_in_progress
// Without the header, the handler just runs.
class IdempotentRequests {
public:
    using Handler = std::function<drogon::Task<drogon::HttpResponsePtr>()>;

    explicit IdempotentRequests(std::shared_ptr<shared::IdempotencyStore> store);

    [[nodiscard]] drogon::Task<drogon::HttpResponsePtr> handle(drogon::HttpRequestPtr request, Handler handler) const;

    // 1 to 255 letters, digits, '-' or '_' (a UUID fits).
    [[nodiscard]] static bool isValidKey(std::string_view key);
    // SHA-256 of method, path and body.
    [[nodiscard]] static std::string fingerprint(const drogon::HttpRequestPtr& request);

private:
    [[nodiscard]] drogon::Task<drogon::HttpResponsePtr> replay(std::string key, std::string requestFingerprint) const;

    std::shared_ptr<shared::IdempotencyStore> store_;
};

} // namespace tripsplit::api
