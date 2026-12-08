#pragma once

#include <chrono>
#include <memory>
#include <optional>
#include <string>

#include <drogon/orm/DbClient.h>

#include "shared/idempotency/IdempotencyStore.h"
#include "shared/time/Clock.h"

namespace tripsplit::shared {

// IdempotencyStore on the idempotency_keys table (migration 0004). Keys older than `retention` are deleted.
class SqliteIdempotencyStore final : public IdempotencyStore {
public:
    SqliteIdempotencyStore(std::shared_ptr<const Clock> clock, std::chrono::seconds retention,
                           std::string dbClientName = "default");

    drogon::Task<bool> reserve(std::string key, std::string fingerprint) override;
    drogon::Task<std::optional<IdempotencyRecord>> find(std::string key) override;
    drogon::Task<> complete(std::string key, StoredResponse response) override;
    drogon::Task<> release(std::string key) override;

private:
    [[nodiscard]] drogon::orm::DbClientPtr dbClient() const;

    std::shared_ptr<const Clock> clock_;
    std::chrono::seconds retention_;
    std::string dbClientName_;
};

} // namespace tripsplit::shared
