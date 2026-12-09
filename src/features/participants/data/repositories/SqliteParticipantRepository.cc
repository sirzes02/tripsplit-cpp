#include "features/participants/data/repositories/SqliteParticipantRepository.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/Criteria.h>
#include <drogon/orm/Exception.h>

#include "Participants.h"
#include "Trips.h"
#include "features/participants/data/mappers/ParticipantMapper.h"
#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "shared/db/KeysetPage.h"
#include "shared/db/SqliteErrors.h"
#include "shared/db/VersionedRows.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/Clock.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::participants {

namespace {

using Participants = drogon_model::sqlite3::Participants;
using Trips = drogon_model::sqlite3::Trips;

// Starts the messages of version conflicts: "participant was changed by someone else: ..."
constexpr auto kEntityName = "participant";
// The columns of UNIQUE (trip_id, email), as SQLite names them when a write breaks it
constexpr auto kTripEmailColumns = "participants.trip_id, participants.email";

// Lookups, updates and deletes see only the participants of the trip in the URL
shared::ParentScope inTrip(std::string tripId) {
    return shared::ParentScope{.column = Participants::Cols::_trip_id, .value = std::move(tripId)};
}

// Turns a broken constraint of a create or update into a domain error; any other database error is left for the
// caller to rethrow.
void throwIfConstraintFailed(const drogon::orm::DrogonDbException& error) {
    if (shared::isUniqueViolation(error, kTripEmailColumns)) {
        throw shared::ConflictError("email is already used by another participant of this trip");
    }

    // The only foreign key a create or update can break is trip_id
    if (shared::isForeignKeyViolation(error)) {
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
    co_return co_await shared::existsByPrimaryKey<Trips>(dbClient(), std::move(tripId));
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
            co_await shared::throwIfVersionConflict<Participants>(dbClient(), std::move(participantId), expectedVersion,
                                                                  kEntityName, inTrip(std::move(tripId)));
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
    try {
        co_return co_await shared::deleteVersioned<Participants>(dbClient(), std::move(participantId), expectedVersion,
                                                                 kEntityName, inTrip(std::move(tripId)));
    } catch (const drogon::orm::DrogonDbException& error) {
        // expenses, expense_shares and settlements point at participants with no ON DELETE action, so SQLite refuses
        if (shared::isForeignKeyViolation(error)) {
            throw shared::ConflictError(
                "participant is used by expenses or settlements of the trip: change or delete them first");
        }

        throw;
    }
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteParticipantRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::participants
