#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <drogon/utils/coroutine.h>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::participants {

// Every participant belongs to a trip: each method takes the tripId of the URL, and a participant of another trip is
// treated as one that does not exist.
class ParticipantRepository {
public:
    virtual ~ParticipantRepository() = default;

    // Throws shared::NotFoundError if the trip does not exist and shared::ConflictError if another participant of
    // the trip already has the email.
    virtual drogon::Task<Participant> create(std::string tripId, NewParticipant newParticipant) = 0;
    virtual drogon::Task<bool> tripExists(std::string tripId) = 0;
    // Up to `limit` participants of the trip ordered by createdAt then id, both descending, starting right after
    // `after` (or at the newest one). nextCursor is set only when more participants follow.
    virtual drogon::Task<shared::Page<Participant>> findPage(std::string tripId, std::size_t limit,
                                                             std::optional<shared::Cursor> after) = 0;
    virtual drogon::Task<std::optional<Participant>> findById(std::string tripId, std::string participantId) = 0;
    // Writes only if the participant is still at `expectedVersion` (any version when nullopt): bumps version, sets
    // updatedAt. Returns nullopt if the participant does not exist in the trip; throws shared::VersionConflictError if
    // its version is different and shared::ConflictError if another participant of the trip has the new email.
    virtual drogon::Task<std::optional<Participant>> update(std::string tripId, std::string participantId,
                                                            NewParticipant changes,
                                                            std::optional<std::int64_t> expectedVersion) = 0;
    // Returns false if the participant does not exist in the trip; throws shared::VersionConflictError as update does
    // and shared::ConflictError if an expense of the trip names the participant (as payer or in its shares).
    virtual drogon::Task<bool> remove(std::string tripId, std::string participantId,
                                      std::optional<std::int64_t> expectedVersion) = 0;
};

} // namespace tripsplit::participants
