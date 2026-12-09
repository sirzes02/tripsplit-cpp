#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "mocks/RepositorySpyBase.h"
#include "shared/errors/ConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::participants {

class ParticipantRepositorySpy final : public ParticipantRepository,
                                       public testsupport::RepositorySpyBase<Participant, NewParticipant> {
public:
    ParticipantRepositorySpy() : RepositorySpyBase("participant-1") {}

    // ParticipantRepository
    drogon::Task<Participant> create(std::string tripId, NewParticipant newParticipant) override {
        co_return recordCreate(std::move(tripId), std::move(newParticipant));
    }

    drogon::Task<bool> tripExists(std::string tripId) override { co_return recordTripExists(tripId); }

    drogon::Task<shared::Page<Participant>> findPage(std::string tripId, std::size_t limit,
                                                     std::optional<shared::Cursor> after) override {
        co_return recordFindPage(std::move(tripId), limit, std::move(after));
    }

    drogon::Task<std::optional<Participant>> findById(std::string tripId, std::string participantId) override {
        co_return recordFindById(tripId, participantId);
    }

    drogon::Task<std::optional<Participant>> update(std::string tripId, std::string participantId,
                                                    NewParticipant changes,
                                                    std::optional<std::int64_t> expectedVersion) override {
        co_return recordUpdate(tripId, participantId, std::move(changes), expectedVersion);
    }

    drogon::Task<bool> remove(std::string tripId, std::string participantId,
                              std::optional<std::int64_t> expectedVersion) override {
        co_return recordRemove(tripId, participantId, expectedVersion);
    }

protected:
    Participant makeEntity(const TripId& tripId, NewParticipant newParticipant) const override {
        return Participant{
            .id = stubbedId,
            .tripId = tripId.value_or(""),
            .name = std::move(newParticipant.name),
            .email = std::move(newParticipant.email),
            .createdAt = stubbedCreatedAt,
            .updatedAt = stubbedCreatedAt,
            .version = 1,
        };
    }

    void applyChanges(Participant& participant, NewParticipant changes) const override {
        participant.name = std::move(changes.name);
        participant.email = std::move(changes.email);
    }

    // Same contract as the real repository: an email is unique within its trip
    void checkWrite(const TripId& tripId, const NewParticipant& participant,
                    const std::optional<std::string>& exceptId) const override {
        if (!participant.email) {
            return; // participants without email never clash
        }

        const bool taken = std::ranges::any_of(stubbedItems, [&](const Participant& stored) {
            return stored.tripId == tripId && stored.email == participant.email &&
                   (!exceptId || stored.id != *exceptId);
        });

        if (taken) {
            throw shared::ConflictError("email taken");
        }
    }
};

} // namespace tripsplit::participants
