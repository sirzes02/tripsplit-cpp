#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <drogon/orm/DbClient.h>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "shared/ids/IdGenerator.h"
#include "shared/time/Clock.h"

namespace tripsplit::settlements {

class SqliteSettlementRepository final : public SettlementRepository {
public:
    // The clock sets createdAt and updatedAt, the generator the ids; the DB client is looked up by name on each call.
    SqliteSettlementRepository(std::shared_ptr<const shared::Clock> clock,
                               std::shared_ptr<shared::IdGenerator> idGenerator, std::string dbClientName = "default");

    drogon::Task<Settlement> create(std::string tripId, NewSettlement newSettlement) override;
    drogon::Task<bool> tripExists(std::string tripId) override;
    drogon::Task<shared::Page<Settlement>> findPage(std::string tripId, std::size_t limit,
                                                    std::optional<shared::Cursor> after) override;
    drogon::Task<std::optional<Settlement>> findById(std::string tripId, std::string settlementId) override;
    drogon::Task<std::optional<Settlement>> update(std::string tripId, std::string settlementId, NewSettlement changes,
                                                   std::optional<std::int64_t> expectedVersion) override;
    drogon::Task<bool> remove(std::string tripId, std::string settlementId,
                              std::optional<std::int64_t> expectedVersion) override;

private:
    [[nodiscard]] drogon::orm::DbClientPtr dbClient() const;

    std::shared_ptr<const shared::Clock> clock_;
    std::shared_ptr<shared::IdGenerator> idGenerator_;
    std::string dbClientName_;
};

} // namespace tripsplit::settlements
