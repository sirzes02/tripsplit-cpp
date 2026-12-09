#include "features/expenses/data/repositories/SqliteExpenseRepository.h"

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <drogon/HttpAppFramework.h>

#include "features/expenses/data/mappers/ExpenseMapper.h"
#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/ExpenseShare.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "shared/db/KeysetPage.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/ids/IdGenerator.h"
#include "shared/json/JsonText.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/Clock.h"
#include "shared/time/DateFormat.h"
#include <Expenses.h>

// An expense and its shares are written in one transaction, so they are stored together or not at all. Inside a
// transaction every query goes through it, never through dbClient(): the pool has one connection (config.json), which
// the transaction holds until it ends, so a query on dbClient() would wait for it forever.
//
// The helpers take any DbClientPtr so they work with dbClient() and with a transaction alike.

namespace tripsplit::expenses {

namespace {

using Expenses = drogon_model::sqlite3::Expenses;
using SharesByExpenseId = std::map<std::string, std::vector<ExpenseShare>>;

constexpr auto kVersionConflictMessage = "expense was changed by someone else: get it again and retry";

// ["a","b"] for `IN (SELECT value FROM json_each(?))`: a list of any length in one bound parameter, no SQL built
// from request values.
template <typename Strings> std::string toJsonArray(const Strings& values) {
    Json::Value array(Json::arrayValue);

    for (const auto& value : values) {
        array.append(value);
    }

    return shared::toCompactJson(array);
}

drogon::Task<> requireTrip(drogon::orm::DbClientPtr client, std::string tripId) {
    const auto result = co_await client->execSqlCoro("SELECT 1 FROM trips WHERE id = ?", tripId);

    if (result.empty()) {
        throw shared::NotFoundError("trip not found");
    }
}

// The payer and everyone in the shares must be participants of this trip. The foreign keys only check that they exist
// in some trip.
drogon::Task<> requireParticipantsOfTrip(drogon::orm::DbClientPtr client, std::string tripId,
                                         std::string paidByParticipantId, std::vector<ExpenseShare> shares) {
    std::set<std::string> participantIds{std::move(paidByParticipantId)};

    for (auto& share : shares) {
        participantIds.insert(std::move(share.participantId));
    }

    const auto result = co_await client->execSqlCoro(
        "SELECT COUNT(*) AS found FROM participants WHERE trip_id = ? AND id IN (SELECT value FROM json_each(?))",
        tripId, toJsonArray(participantIds));

    if (result[0]["found"].as<std::int64_t>() != static_cast<std::int64_t>(participantIds.size())) {
        throw shared::ValidationError(
            "paidByParticipantId and every participantId of shares must be participants of the trip");
    }
}

drogon::Task<> insertShares(drogon::orm::DbClientPtr client, std::string expenseId, std::vector<ExpenseShare> shares) {
    for (const auto& share : shares) {
        co_await client->execSqlCoro("INSERT INTO expense_shares (expense_id, participant_id, share_basis_points, "
                                     "amount_owed_cents) VALUES (?, ?, ?, ?)",
                                     expenseId, share.participantId, share.shareBasisPoints, share.amountOwedCents);
    }
}

// The shares of several expenses in one query, each list in the order it was written (rowid).
drogon::Task<SharesByExpenseId> findShares(drogon::orm::DbClientPtr client, std::vector<std::string> expenseIds) {
    const auto result = co_await client->execSqlCoro(
        "SELECT * FROM expense_shares WHERE expense_id IN (SELECT value FROM json_each(?)) ORDER BY rowid",
        toJsonArray(expenseIds));
    SharesByExpenseId shares;

    for (const auto& row : result) {
        shares[row["expense_id"].as<std::string>()].push_back(ExpenseMapper::shareFromRow(row));
    }

    co_return shares;
}

drogon::Task<bool> expenseExists(drogon::orm::DbClientPtr client, std::string tripId, std::string expenseId) {
    const auto result =
        co_await client->execSqlCoro("SELECT 1 FROM expenses WHERE id = ? AND trip_id = ?", expenseId, tripId);
    co_return !result.empty();
}

} // namespace

SqliteExpenseRepository::SqliteExpenseRepository(std::shared_ptr<const shared::Clock> clock,
                                                 std::shared_ptr<shared::IdGenerator> idGenerator,
                                                 std::string dbClientName)
    : clock_(std::move(clock)), idGenerator_(std::move(idGenerator)), dbClientName_(std::move(dbClientName)) {}

drogon::Task<Expense> SqliteExpenseRepository::create(std::string tripId, NewExpense newExpense) {
    const auto now = clock_->now();
    const Expense expense{
        .id = idGenerator_->newId(),
        .tripId = std::move(tripId),
        .description = std::move(newExpense.description),
        .amountCents = newExpense.amountCents,
        .currencyCode = std::move(newExpense.currencyCode),
        .paidByParticipantId = std::move(newExpense.paidByParticipantId),
        .occurredAt = newExpense.occurredAt,
        .shares = std::move(newExpense.shares),
        .createdAt = now,
        .updatedAt = now,
        .version = 1,
    };

    // Commits when the last reference goes away, at the end of this function, unless rolled back
    const auto transaction = co_await dbClient()->newTransactionCoro();

    try {
        co_await requireTrip(transaction, expense.tripId);
        co_await requireParticipantsOfTrip(transaction, expense.tripId, expense.paidByParticipantId, expense.shares);

        drogon::orm::CoroMapper<Expenses> mapper(transaction);
        co_await mapper.insert(ExpenseMapper::toModel(expense));
        co_await insertShares(transaction, expense.id, expense.shares);
    } catch (...) {
        transaction->rollback();
        throw;
    }

    co_return expense;
}

drogon::Task<bool> SqliteExpenseRepository::tripExists(std::string tripId) {
    const auto result = co_await dbClient()->execSqlCoro("SELECT 1 FROM trips WHERE id = ?", tripId);
    co_return !result.empty();
}

drogon::Task<shared::Page<Expense>> SqliteExpenseRepository::findPage(std::string tripId, std::size_t limit,
                                                                      std::optional<shared::Cursor> after) {
    using drogon::orm::CompareOperator;
    using drogon::orm::Criteria;

    // A read-only transaction: the expenses and their shares are read from the same state of the database
    const auto transaction = co_await dbClient()->newTransactionCoro();

    auto page = co_await shared::findKeysetPage<Expenses>(
        transaction, limit, std::move(after), [](const Expenses& model) { return ExpenseMapper::toDomain(model, {}); },
        Criteria(Expenses::Cols::_trip_id, CompareOperator::EQ, std::move(tripId)));

    if (page.items.empty()) {
        co_return page;
    }

    std::vector<std::string> expenseIds;
    expenseIds.reserve(page.items.size());

    for (const auto& expense : page.items) {
        expenseIds.push_back(expense.id);
    }

    // One query for the shares of the whole page instead of one per expense
    auto shares = co_await findShares(transaction, std::move(expenseIds));

    for (auto& expense : page.items) {
        expense.shares = std::move(shares[expense.id]);
    }

    co_return page;
}

drogon::Task<std::optional<Expense>> SqliteExpenseRepository::findById(std::string tripId, std::string expenseId) {
    const auto transaction = co_await dbClient()->newTransactionCoro();
    const auto result =
        co_await transaction->execSqlCoro("SELECT * FROM expenses WHERE id = ? AND trip_id = ?", expenseId, tripId);

    if (result.empty()) {
        co_return std::nullopt;
    }

    auto shares = co_await findShares(transaction, {expenseId});

    co_return ExpenseMapper::toDomain(Expenses(result[0]), std::move(shares[expenseId]));
}

drogon::Task<std::optional<Expense>> SqliteExpenseRepository::update(std::string tripId, std::string expenseId,
                                                                     NewExpense changes,
                                                                     std::optional<std::int64_t> expectedVersion) {
    const auto updatedAt = shared::formatTimestamp(clock_->now());
    const auto transaction = co_await dbClient()->newTransactionCoro();

    try {
        // Inside the transaction nothing changes between these checks and the writes
        if (!co_await expenseExists(transaction, tripId, expenseId)) {
            transaction->rollback();
            co_return std::nullopt;
        }

        co_await requireParticipantsOfTrip(transaction, tripId, changes.paidByParticipantId, changes.shares);

        // NULL matches any version; RETURNING gives back exactly what was written
        const auto result = co_await transaction->execSqlCoro(
            "UPDATE expenses SET description = ?, amount_cents = ?, currency_code = ?, paid_by_participant_id = ?, "
            "occurred_at = ?, updated_at = ?, version = version + 1 WHERE id = ? AND trip_id = ? AND (? IS NULL OR "
            "version = ?) RETURNING *",
            changes.description, changes.amountCents, changes.currencyCode, changes.paidByParticipantId,
            shared::formatTimestamp(changes.occurredAt), updatedAt, expenseId, tripId, expectedVersion,
            expectedVersion);

        // The expense exists, so only its version can have kept the UPDATE from matching
        if (result.empty()) {
            throw shared::VersionConflictError(kVersionConflictMessage);
        }

        // The shares are replaced whole: simpler than working out which ones changed, and there are few
        co_await transaction->execSqlCoro("DELETE FROM expense_shares WHERE expense_id = ?", expenseId);
        co_await insertShares(transaction, expenseId, changes.shares);

        co_return ExpenseMapper::toDomain(Expenses(result[0]), std::move(changes.shares));
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

drogon::Task<bool> SqliteExpenseRepository::remove(std::string tripId, std::string expenseId,
                                                   std::optional<std::int64_t> expectedVersion) {
    // expense_shares go with it (ON DELETE CASCADE), in the same statement
    const auto result = co_await dbClient()->execSqlCoro(
        "DELETE FROM expenses WHERE id = ? AND trip_id = ? AND (? IS NULL OR version = ?)", expenseId, tripId,
        expectedVersion, expectedVersion);

    if (result.affectedRows() == 0) {
        // Still there after a delete that matched nothing: the version was different
        if (co_await expenseExists(dbClient(), std::move(tripId), std::move(expenseId))) {
            throw shared::VersionConflictError(kVersionConflictMessage);
        }

        co_return false;
    }

    co_return true;
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the repository is built.
drogon::orm::DbClientPtr SqliteExpenseRepository::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::expenses
