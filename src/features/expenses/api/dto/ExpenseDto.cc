#include "features/expenses/api/dto/ExpenseDto.h"

#include "api/json/JsonFields.h"
#include "features/expenses/domain/models/ExpenseShare.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "shared/errors/ValidationError.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::expenses {

NewExpense ExpenseDto::fromJson(const Json::Value& json) {
    api::requireObject(json);

    NewExpense expense{.description = api::requireString(json, "description"),
                       .amountCents = api::requireInt64(json, "amountCents"),
                       .currencyCode = api::requireString(json, "currencyCode"),
                       .paidByParticipantId = api::requireString(json, "paidByParticipantId"),
                       .occurredAt = api::requireTimestamp(json, "occurredAt"),
                       .shares = {}};

    for (const Json::Value& item : api::requireArray(json, "shares")) {
        if (!item.isObject()) {
            throw shared::ValidationError("each item of shares must be an object");
        }

        expense.shares.push_back(ExpenseShare{.participantId = api::requireString(item, "participantId"),
                                              .shareBasisPoints = api::requireInt64(item, "shareBasisPoints"),
                                              .amountOwedCents = 0});
    }

    return expense;
}

Json::Value ExpenseDto::toJson(const Expense& expense) {
    Json::Value shares(Json::arrayValue);

    for (const auto& share : expense.shares) {
        Json::Value item;
        item["participantId"] = share.participantId;
        item["shareBasisPoints"] = static_cast<Json::Int64>(share.shareBasisPoints);
        item["amountOwedCents"] = static_cast<Json::Int64>(share.amountOwedCents);
        shares.append(item);
    }

    Json::Value json;
    json["id"] = expense.id;
    json["tripId"] = expense.tripId;
    json["description"] = expense.description;
    json["amountCents"] = static_cast<Json::Int64>(expense.amountCents);
    json["currencyCode"] = expense.currencyCode;
    json["paidByParticipantId"] = expense.paidByParticipantId;
    json["occurredAt"] = shared::formatTimestamp(expense.occurredAt);
    json["shares"] = shares;
    json["createdAt"] = shared::formatTimestamp(expense.createdAt);
    json["updatedAt"] = shared::formatTimestamp(expense.updatedAt);
    json["version"] = static_cast<Json::Int64>(expense.version);

    return json;
}

} // namespace tripsplit::expenses
