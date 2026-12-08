#pragma once

#include <optional>
#include <string>
#include <vector>

#include <drogon/orm/DbClient.h>

#include "features/trips/domain/models/NewTrip.h"
#include "features/trips/domain/repositories/TripRepository.h"

namespace tripsplit::trips {

class SqliteTripRepository final : public TripRepository {
public:
    explicit SqliteTripRepository(std::string dbClientName = "default");

    drogon::Task<Trip> create(NewTrip newTrip) override;
    drogon::Task<std::vector<Trip>> findAll() override;
    drogon::Task<std::optional<Trip>> findById(std::string tripid) override;
    drogon::Task<std::optional<Trip>> update(std::string tripId, NewTrip changes) override;
    drogon::Task<bool> remove(std::string tripId) override;

private:
    [[nodiscard]] drogon::orm::DbClientPtr dbClient() const;

    std::string dbClientName_;
};

} // namespace tripsplit::trips
