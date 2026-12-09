#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <drogon/orm/DbClient.h>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "shared/ids/IdGenerator.h"
#include "shared/time/Clock.h"

namespace tripsplit::participants {

class SqliteParticipantRepository final : public ParticipantRepository {
public:
    // The clock sets createdAt and updatedAt, the generator the ids; the DB client is looked up by name on each call.
    SqliteParticipantRepository(std::shared_ptr<const shared::Clock> clock,
                                std::shared_ptr<shared::IdGenerator> idGenerator, std::string dbClientName = "default");

    drogon::Task<Participant> create(std::string tripId, NewParticipant newParticipant) override;
    drogon::Task<bool> tripExists(std::string tripId) override;
    drogon::Task<shared::Page<Participant>> findPage(std::string tripId, std::size_t limit,
                                                     std::optional<shared::Cursor> after) override;
    drogon::Task<std::optional<Participant>> findById(std::string tripId, std::string participantId) override;
    drogon::Task<std::optional<Participant>> update(std::string tripId, std::string participantId,
                                                    NewParticipant changes,
                                                    std::optional<std::int64_t> expectedVersion) override;
    drogon::Task<bool> remove(std::string tripId, std::string participantId,
                              std::optional<std::int64_t> expectedVersion) override;

private:
    [[nodiscard]] drogon::orm::DbClientPtr dbClient() const;
    // Call after a versioned write that matched no row: throws shared::VersionConflictError if the participant exists
    // in the trip with another version, and returns if it does not exist (the caller reports not found).
    drogon::Task<> throwIfVersionConflict(std::string tripId, std::string participantId,
                                          std::optional<std::int64_t> expectedVersion);

    std::shared_ptr<const shared::Clock> clock_;
    std::shared_ptr<shared::IdGenerator> idGenerator_;
    std::string dbClientName_;
};

} // namespace tripsplit::participants
