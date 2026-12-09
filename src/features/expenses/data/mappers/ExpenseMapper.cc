#include "features/expenses/data/mappers/ExpenseMapper.h"

#include <cstdint>
#include <string>
#include <utility>

#include "features/expenses/domain/models/Expense.h"
#include "features/expenses/domain/models/ExpenseShare.h"
#include "shared/db/StoredValues.h"
#include "shared/time/DateFormat.h"
#include <Expenses.h>

namespace tripsplit::expenses {

namespace {

constexpr auto kTable = "expenses";

} // namespace

Expense ExpenseMapper::toDomain(const drogon_model::sqlite3::Expenses& model, std::vector<ExpenseShare> shares) {
    return Expense{
        .id = model.getValueOfId(),
        .tripId = model.getValueOfTripId(),
        .description = model.getValueOfDescription(),
        .amountCents = model.getValueOfAmountCents(),
        .currencyCode = model.getValueOfCurrencyCode(),
        .paidByParticipantId = model.getValueOfPaidByParticipantId(),
        .occurredAt = shared::parseStoredTimestamp(model.getValueOfOccurredAt(), kTable),
        .shares = std::move(shares),
        .createdAt = shared::parseStoredTimestamp(model.getValueOfCreatedAt(), kTable),
        .updatedAt = shared::parseStoredTimestamp(model.getValueOfUpdatedAt(), kTable),
        .version = model.getValueOfVersion(),
    };
}

drogon_model::sqlite3::Expenses ExpenseMapper::toModel(const Expense& expense) {
    drogon_model::sqlite3::Expenses model;
    model.setId(expense.id);
    model.setTripId(expense.tripId);
    model.setDescription(expense.description);
    model.setAmountCents(expense.amountCents);
    model.setCurrencyCode(expense.currencyCode);
    model.setPaidByParticipantId(expense.paidByParticipantId);
    model.setOccurredAt(shared::formatTimestamp(expense.occurredAt));
    model.setCreatedAt(shared::formatTimestamp(expense.createdAt));
    model.setUpdatedAt(shared::formatTimestamp(expense.updatedAt));
    model.setVersion(expense.version);

    return model;
}

ExpenseShare ExpenseMapper::shareFromRow(const drogon::orm::Row& row) {
    return ExpenseShare{.participantId = row["participant_id"].as<std::string>(),
                        .shareBasisPoints = row["share_basis_points"].as<std::int64_t>(),
                        .amountOwedCents = row["amount_owed_cents"].as<std::int64_t>()};
}

} // namespace tripsplit::expenses
