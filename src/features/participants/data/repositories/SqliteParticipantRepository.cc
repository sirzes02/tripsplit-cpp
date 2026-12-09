#include "features/participants/data/repositories/SqliteParticipantRepository.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/Criteria.h>
#include <drogon/orm/Exception.h>

#include "Participants.h"
#include "features/participants/data/mappers/ParticipantMapper.h"
#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "shared/db/KeysetPage.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/Clock.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::participants {

namespace {

using Participants = drogon_model::sqlite3::Participants;

// How SQLite reports a write that breaks UNIQUE (trip_id, email)
constexpr std::string_view kEmailTakenMessage = "UNIQUE constraint failed: participants.trip_id, participants.email";
// How SQLite reports a broken foreign key (needs PRAGMA foreign_keys = ON, see SqlitePragmas.h): on insert, trip_id is
// not in trips; on delete, an expense still names the participant
constexpr std::string_view kForeignKeyFailedMessage = "FOREIGN KEY constraint failed";

// Turns the database error into a domain error; any other database error is left for the caller to rethrow.
void throwIfConstraintFailed(const drogon::orm::DrogonDbException& error) {
    const std::string_view message = error.base().what();

    if (message.find(kEmailTakenMessage) != std::string_view::npos) {
        throw shared::ConflictError("email is already used by another participant of this trip");
    }

    if (message.find(kForeignKeyFailedMessage) != std::string_view::npos) {
        throw shared::NotFoundError("trip not found");
    }
}

} // namespace

SqliteParticipantRepository::SqliteParticipantRepository(std::shared_ptr<const shared::Clock> clock,
                                                         std::shared_ptr<shared::IdGenerator> idGenerator,
                                                         std::string dbClientName)
    : clock_(std::move(clock)), idGenerator_(std::move(idGenerator)), dbClientName_(std::move(dbClientName)) {}

drogon::Task<Participant> SqliteParticipantRepository::create(std::string tripId, NewParticipant newParticipant) {
    const auto now = clock_->now();
    const Participant participant{
        .id = idGenerator_->newId(),
        .tripId = std::move(tripId),
        .name = std::move(newParticipant.name),
        .email = std::move(newParticipant.email),
        .createdAt = now,
        .updatedAt = now,
        .version = 1,
    };

    drogon::orm::CoroMapper<Participants> mapper(dbClient());

    try {
        // The foreign key checks that the trip exists in the same statement: no gap for it to be deleted in between
        co_await mapper.insert(ParticipantMapper::toModel(participant));
    } catch (const drogon::orm::DrogonDbException& error) {
        throwIfConstraintFailed(error);
        throw;
    }

    co_return participant;
}

drogon::Task<bool> SqliteParticipantRepository::tripExists(std::string tripId) {
    const auto result = co_await dbClient()->execSqlCoro("SELECT 1 FROM trips WHERE id = ?", tripId);
    co_return !result.empty();
}

drogon::Task<shared::Page<Participant>> SqliteParticipantRepository::findPage(std::string tripId, std::size_t limit,
                                                                              std::optional<shared::Cursor> after) {
    using drogon::orm::CompareOperator;
    using drogon::orm::Criteria;

    co_return co_await shared::findKeysetPage<Participants>(
        dbClient(), limit, std::move(after), ParticipantMapper::toDomain,
        Criteria(Participants::Cols::_trip_id, CompareOperator::EQ, std::move(tripId)));
}

drogon::Task<std::optional<Participant>> SqliteParticipantRepository::findById(std::string tripId,
                                                                               std::string participantId) {
    const auto result = co_await dbClient()->execSqlCoro("SELECT * FROM participants WHERE id = ? AND trip_id = ?",
                                                         participantId, tripId);

    if (result.empty()) {
        co_return std::nullopt;
    }

    co_return ParticipantMapper::toDomain(Participants(result[0]));
}

drogon::Task<std::optional<Participant>>
SqliteParticipantRepository::update(std::string tripId, std::string participantId, NewParticipant changes,
                                    std::optional<std::int64_t> expectedVersion) {
    const auto updatedAt = shared::formatTimestamp(clock_->now());

    try {
        // One statement checks the trip and the version, writes and returns the stored row (RETURNING, SQLite 3.35+):
        // two clients cannot both update from the same version, and the response is exactly what was written. NULL
        // matches any version; a nullopt email is stored as NULL.
        const auto result = co_await dbClient()->execSqlCoro(
            "UPDATE participants SET name = ?, email = ?, updated_at = ?, version = version + 1 "
            "WHERE id = ? AND trip_id = ? AND (? IS NULL OR version = ?) RETURNING *",
            changes.name, changes.email, updatedAt, participantId, tripId, expectedVersion, expectedVersion);

        if (result.empty()) {
            co_await throwIfVersionConflict(std::move(tripId), std::move(participantId), expectedVersion);
            co_return std::nullopt;
        }

        co_return ParticipantMapper::toDomain(Participants(result[0]));
    } catch (const drogon::orm::DrogonDbException& error) {
        throwIfConstraintFailed(error);
        throw;
    }
}

drogon::Task<bool> SqliteParticipantRepository::remove(std::string tripId, std::string participantId,
                                                       std::optional<std::int64_t> expectedVersion) {
    drogon::orm::Result result{nullptr};

    try {
        result = co_await dbClient()->execSqlCoro(
            "DELETE FROM participants WHERE id = ? AND trip_id = ? AND (? IS NULL OR version = ?)", participantId,
            tripId, expectedVersion, expectedVersion);
    } catch (const drogon::orm::DrogonDbException& error) {
        // expenses and expense_shares point at participants with no ON DELETE action, so SQLite refuses
        if (std::string_view(error.base().what()).find(kForeignKeyFailedMessage) != std::string_view::npos) {
            throw shared::ConflictError("participant is used by expenses of the trip: change or delete them first");
        }

        throw;
    }

    if (result.affectedRows() == 0) {
        co_await throwIfVersionConflict(std::move(tripId), std::move(participantId), expectedVersion);
        co_return false;
    }

    co_return true;
}

drogon::Task<> SqliteParticipantRepository::throwIfVersionConflict(std::string tripId, std::string participantId,
                                                                   std::optional<std::int64_t> expectedVersion) {
    if (expectedVersion && (co_await findById(std::move(tripId), std::move(participantId))).has_value()) {
        throw shared::VersionConflictError("participant was changed by someone else: get it again and retry");
    }
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteParticipantRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::participants
