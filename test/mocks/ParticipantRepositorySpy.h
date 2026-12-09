#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::participants {

class ParticipantRepositorySpy final : public ParticipantRepository {
public:
    // Stubbed Data
    std::string stubbedId = "participant-1";
    std::chrono::sys_seconds stubbedCreatedAt{};
    std::set<std::string> stubbedTripIds{"trip-1"};
    std::vector<Participant> stubbedParticipants;
    shared::Page<Participant> stubbedPage;

    // Error Injection
    std::optional<std::runtime_error> errorToThrow;

    // Call Counts
    int createCallCount = 0;
    std::optional<std::string> lastCreateTripId;
    std::optional<NewParticipant> lastCreatedParticipant;
    int tripExistsCallCount = 0;
    int findPageCallCount = 0;
    std::optional<std::string> lastPageTripId;
    std::optional<std::size_t> lastPageLimit;
    std::optional<shared::Cursor> lastPageAfter;
    int findByIdCallCount = 0;
    std::optional<std::string> lastFoundParticipantId;
    int updateCallCount = 0;
    std::optional<std::string> lastUpdatedParticipantId;
    std::optional<NewParticipant> lastUpdateChanges;
    std::optional<std::int64_t> lastUpdateExpectedVersion;
    int removeCallCount = 0;
    std::optional<std::string> lastRemovedParticipantId;
    std::optional<std::int64_t> lastRemoveExpectedVersion;

    // ParticipantRepository
    drogon::Task<Participant> create(std::string tripId, NewParticipant newParticipant) override {
        ++createCallCount;
        lastCreateTripId = tripId;
        lastCreatedParticipant = newParticipant;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        if (!stubbedTripIds.contains(tripId)) {
            throw shared::NotFoundError("trip not found");
        }

        throwIfEmailTaken(tripId, newParticipant.email, std::nullopt);

        co_return Participant{
            .id = stubbedId,
            .tripId = tripId,
            .name = newParticipant.name,
            .email = newParticipant.email,
            .createdAt = stubbedCreatedAt,
            .updatedAt = stubbedCreatedAt,
            .version = 1,
        };
    }

    drogon::Task<bool> tripExists(std::string tripId) override {
        ++tripExistsCallCount;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedTripIds.contains(tripId);
    }

    drogon::Task<shared::Page<Participant>> findPage(std::string tripId, std::size_t limit,
                                                     std::optional<shared::Cursor> after) override {
        ++findPageCallCount;
        lastPageTripId = std::move(tripId);
        lastPageLimit = limit;
        lastPageAfter = std::move(after);

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedPage;
    }

    drogon::Task<std::optional<Participant>> findById(std::string tripId, std::string participantId) override {
        ++findByIdCallCount;
        lastFoundParticipantId = participantId;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, participantId);

        if (match == stubbedParticipants.end()) {
            co_return std::nullopt;
        }

        co_return *match;
    }

    drogon::Task<std::optional<Participant>> update(std::string tripId, std::string participantId,
                                                    NewParticipant changes,
                                                    std::optional<std::int64_t> expectedVersion) override {
        ++updateCallCount;
        lastUpdatedParticipantId = participantId;
        lastUpdateChanges = changes;
        lastUpdateExpectedVersion = expectedVersion;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, participantId);

        if (match == stubbedParticipants.end()) {
            co_return std::nullopt;
        }

        throwIfVersionDiffers(*match, expectedVersion);
        throwIfEmailTaken(tripId, changes.email, participantId);

        match->name = std::move(changes.name);
        match->email = std::move(changes.email);
        ++match->version;

        co_return *match;
    }

    drogon::Task<bool> remove(std::string tripId, std::string participantId,
                              std::optional<std::int64_t> expectedVersion) override {
        ++removeCallCount;
        lastRemovedParticipantId = participantId;
        lastRemoveExpectedVersion = expectedVersion;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, participantId);

        if (match == stubbedParticipants.end()) {
            co_return false;
        }

        throwIfVersionDiffers(*match, expectedVersion);
        stubbedParticipants.erase(match);

        co_return true;
    }

private:
    std::vector<Participant>::iterator find(const std::string& tripId, const std::string& participantId) {
        return std::ranges::find_if(stubbedParticipants, [&](const Participant& participant) {
            return participant.tripId == tripId && participant.id == participantId;
        });
    }

    // Same contracts as the real repository: a stale expectedVersion and an email taken in the trip are errors
    static void throwIfVersionDiffers(const Participant& participant, std::optional<std::int64_t> expectedVersion) {
        if (expectedVersion && participant.version != *expectedVersion) {
            throw shared::VersionConflictError("version conflict");
        }
    }

    void throwIfEmailTaken(const std::string& tripId, const std::optional<std::string>& email,
                           const std::optional<std::string>& exceptParticipantId) const {
        if (!email) {
            return; // participants without email never clash
        }

        const bool taken = std::ranges::any_of(stubbedParticipants, [&](const Participant& participant) {
            return participant.tripId == tripId && participant.email == email &&
                   (!exceptParticipantId || participant.id != *exceptParticipantId);
        });

        if (taken) {
            throw shared::ConflictError("email taken");
        }
    }
};

} // namespace tripsplit::participants
