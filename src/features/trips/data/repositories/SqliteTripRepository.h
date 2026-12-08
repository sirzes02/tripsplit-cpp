#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <drogon/orm/DbClient.h>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/repositories/TripRepository.h"
#include "shared/ids/IdGenerator.h"
#include "shared/time/Clock.h"

namespace tripsplit::trips {

class SqliteTripRepository final : public TripRepository {
public:
    // The clock sets createdAt and updatedAt, the generator the ids; the DB client is looked up by name on each call.
    SqliteTripRepository(std::shared_ptr<const shared::Clock> clock, std::shared_ptr<shared::IdGenerator> idGenerator,
                         std::string dbClientName = "default");

    drogon::Task<Trip> create(NewTrip newTrip) override;
    drogon::Task<shared::Page<Trip>> findPage(std::size_t limit, std::optional<shared::Cursor> after) override;
    drogon::Task<std::optional<Trip>> findById(std::string tripId) override;
    drogon::Task<std::optional<Trip>> update(std::string tripId, NewTrip changes,
                                             std::optional<std::int64_t> expectedVersion) override;
    drogon::Task<bool> remove(std::string tripId, std::optional<std::int64_t> expectedVersion) override;

private:
    [[nodiscard]] drogon::orm::DbClientPtr dbClient() const;

    std::shared_ptr<const shared::Clock> clock_;
    std::shared_ptr<shared::IdGenerator> idGenerator_;
    std::string dbClientName_;
};

} // namespace tripsplit::trips
