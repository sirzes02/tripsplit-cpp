#pragma once

#include <map>
#include <optional>
#include <string>
#include <utility>

#include "shared/idempotency/IdempotencyStore.h"

namespace tripsplit::shared {

// In-memory IdempotencyStore with the same rules as SqliteIdempotencyStore (no expiry).
class IdempotencyStoreSpy final : public IdempotencyStore {
public:
    std::map<std::string, IdempotencyRecord> records;

    int reserveCallCount = 0;
    int completeCallCount = 0;
    int releaseCallCount = 0;

    drogon::Task<bool> reserve(std::string key, std::string fingerprint) override {
        ++reserveCallCount;
        const auto [entry, inserted] = records.try_emplace(
            std::move(key), IdempotencyRecord{.fingerprint = std::move(fingerprint), .response = {}});
        co_return inserted;
    }

    drogon::Task<std::optional<IdempotencyRecord>> find(std::string key) override {
        const auto match = records.find(key);
        if (match == records.end()) {
            co_return std::nullopt;
        }
        co_return match->second;
    }

    drogon::Task<> complete(std::string key, StoredResponse response) override {
        ++completeCallCount;
        records.at(key).response = std::move(response);
        co_return;
    }

    drogon::Task<> release(std::string key) override {
        ++releaseCallCount;
        records.erase(key);
        co_return;
    }
};

} // namespace tripsplit::shared
