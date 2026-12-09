#include "features/settlements/data/repositories/SqliteSettlementRepository.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <drogon/HttpAppFramework.h>

#include "Settlements.h"
#include "Trips.h"
#include "features/settlements/data/mappers/SettlementMapper.h"
#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
#include "shared/db/KeysetPage.h"
#include "shared/db/VersionedRows.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/ids/IdGenerator.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/Clock.h"
#include "shared/time/DateFormat.h"

// The participants are checked and the settlement written in one transaction, so nothing changes in between. Inside it
// every query goes through the transaction, never through dbClient(): the pool has one connection (config.json).

namespace tripsplit::settlements {

namespace {

using Settlements = drogon_model::sqlite3::Settlements;
using Trips = drogon_model::sqlite3::Trips;

// Starts the messages of version conflicts: "settlement was changed by someone else: ..."
constexpr auto kEntityName = "settlement";

// Lookups, updates and deletes see only the settlements of the trip in the URL
shared::ParentScope inTrip(std::string tripId) {
    return shared::ParentScope{.column = Settlements::Cols::_trip_id, .value = std::move(tripId)};
}

drogon::Task<> requireTrip(drogon::orm::DbClientPtr client, std::string tripId) {
    if (!co_await shared::existsByPrimaryKey<Trips>(std::move(client), std::move(tripId))) {
        throw shared::NotFoundError("trip not found");
    }
}

// Both must be participants of this trip. The foreign keys only check that they exist in some trip. The validator
// already made sure they are different, so two rows must match.
drogon::Task<> requireParticipantsOfTrip(drogon::orm::DbClientPtr client, std::string tripId,
                                         std::string fromParticipantId, std::string toParticipantId) {
    const auto result =
        co_await client->execSqlCoro("SELECT COUNT(*) AS found FROM participants WHERE trip_id = ? AND id IN (?, ?)",
                                     tripId, fromParticipantId, toParticipantId);

    if (result[0]["found"].as<std::int64_t>() != 2) {
        throw shared::ValidationError("fromParticipantId and toParticipantId must be participants of the trip");
    }
}

} // namespace

SqliteSettlementRepository::SqliteSettlementRepository(std::shared_ptr<const shared::Clock> clock,
                                                       std::shared_ptr<shared::IdGenerator> idGenerator,
                                                       std::string dbClientName)
    : clock_(std::move(clock)), idGenerator_(std::move(idGenerator)), dbClientName_(std::move(dbClientName)) {}

drogon::Task<Settlement> SqliteSettlementRepository::create(std::string tripId, NewSettlement newSettlement) {
    const auto now = clock_->now();
    const Settlement settlement{
        .id = idGenerator_->newId(),
        .tripId = std::move(tripId),
        .fromParticipantId = std::move(newSettlement.fromParticipantId),
        .toParticipantId = std::move(newSettlement.toParticipantId),
        .amountCents = newSettlement.amountCents,
        .currencyCode = std::move(newSettlement.currencyCode),
        .paidAt = newSettlement.paidAt,
        .note = std::move(newSettlement.note),
        .createdAt = now,
        .updatedAt = now,
        .version = 1,
    };

    // Commits when the last reference goes away, at the end of this function, unless rolled back
    const auto transaction = co_await dbClient()->newTransactionCoro();

    try {
        co_await requireTrip(transaction, settlement.tripId);
        co_await requireParticipantsOfTrip(transaction, settlement.tripId, settlement.fromParticipantId,
                                           settlement.toParticipantId);

        drogon::orm::CoroMapper<Settlements> mapper(transaction);
        co_await mapper.insert(SettlementMapper::toModel(settlement));
    } catch (...) {
        transaction->rollback();
        throw;
    }

    co_return settlement;
}

drogon::Task<bool> SqliteSettlementRepository::tripExists(std::string tripId) {
    co_return co_await shared::existsByPrimaryKey<Trips>(dbClient(), std::move(tripId));
}

drogon::Task<shared::Page<Settlement>> SqliteSettlementRepository::findPage(std::string tripId, std::size_t limit,
                                                                            std::optional<shared::Cursor> after) {
    using drogon::orm::CompareOperator;
    using drogon::orm::Criteria;

    co_return co_await shared::findKeysetPage<Settlements>(
        dbClient(), limit, std::move(after), [](const Settlements& model) { return SettlementMapper::toDomain(model); },
        Criteria(Settlements::Cols::_trip_id, CompareOperator::EQ, std::move(tripId)));
}

drogon::Task<std::optional<Settlement>> SqliteSettlementRepository::findById(std::string tripId,
                                                                             std::string settlementId) {
    const auto result = co_await dbClient()->execSqlCoro("SELECT * FROM settlements WHERE id = ? AND trip_id = ?",
                                                         settlementId, tripId);

    if (result.empty()) {
        co_return std::nullopt;
    }

    co_return SettlementMapper::toDomain(Settlements(result[0]));
}

drogon::Task<std::optional<Settlement>>
SqliteSettlementRepository::update(std::string tripId, std::string settlementId, NewSettlement changes,
                                   std::optional<std::int64_t> expectedVersion) {
    const auto updatedAt = shared::formatTimestamp(clock_->now());
    const auto transaction = co_await dbClient()->newTransactionCoro();

    try {
        // Inside the transaction nothing changes between these checks and the write
        if (!co_await shared::existsByPrimaryKey<Settlements>(transaction, settlementId, inTrip(tripId))) {
            transaction->rollback();
            co_return std::nullopt;
        }

        co_await requireParticipantsOfTrip(transaction, tripId, changes.fromParticipantId, changes.toParticipantId);

        // NULL matches any version; RETURNING gives back exactly what was written
        const auto result = co_await transaction->execSqlCoro(
            "UPDATE settlements SET from_participant_id = ?, to_participant_id = ?, amount_cents = ?, "
            "currency_code = ?, paid_at = ?, note = ?, updated_at = ?, version = version + 1 WHERE id = ? AND "
            "trip_id = ? AND (? IS NULL OR version = ?) RETURNING *",
            changes.fromParticipantId, changes.toParticipantId, changes.amountCents, changes.currencyCode,
            shared::formatTimestamp(changes.paidAt), changes.note, updatedAt, settlementId, tripId, expectedVersion,
            expectedVersion);

        // The settlement exists, so only its version can have kept the UPDATE from matching
        if (result.empty()) {
            throw shared::versionConflict(kEntityName);
        }

        co_return SettlementMapper::toDomain(Settlements(result[0]));
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

drogon::Task<bool> SqliteSettlementRepository::remove(std::string tripId, std::string settlementId,
                                                      std::optional<std::int64_t> expectedVersion) {
    co_return co_await shared::deleteVersioned<Settlements>(dbClient(), std::move(settlementId), expectedVersion,
                                                            kEntityName, inTrip(std::move(tripId)));
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteSettlementRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::settlements
