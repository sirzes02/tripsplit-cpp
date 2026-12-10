#include "features/expenses/api/dto/ExpenseDto.h"

#include "api/json/JsonFields.h"
#include "api/openapi/Fields.h"
#include "features/expenses/domain/models/ExpenseShare.h"
#include "features/expenses/domain/models/NewExpense.h"
#include "features/expenses/domain/validators/ExpenseValidator.h"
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

api::openapi::Schema ExpenseDto::schema() {
    using api::openapi::Schema;
    namespace fields = api::openapi::fields;

    const auto share =
        Schema::object("The part of the expense one participant owes")
            .property("participantId", fields::id("Id of the participant who owes this part"))
            .property("shareBasisPoints",
                      Schema::integer("Share of the amount in basis points (2500 is 25 %)").minimum(1).maximum(10000))
            .property("amountOwedCents", Schema::integer("What this participant owes, in cents; the server splits "
                                                         "amountCents so the shares add up to it exactly")
                                             .minimum(0));

    return Schema::object("Something a participant paid for the trip, split between participants")
        .property("id", fields::id("Id of the expense"))
        .property("tripId", fields::id("Id of the trip"))
        .property("description", fields::text("What was paid", ExpenseValidator::kMaxDescriptionLength))
        .property("amountCents", fields::amountCents("What was paid"))
        .property("currencyCode", fields::currencyCode())
        .property("paidByParticipantId", fields::id("Id of the participant who paid"))
        .property("occurredAt", fields::timestamp("When it was paid"))
        .property("shares", Schema::array(share, "Who owes what").minItems(1).maxItems(ExpenseValidator::kMaxShares))
        .property("createdAt", fields::timestamp("When it was created"))
        .property("updatedAt", fields::timestamp("When it last changed"))
        .property("version", fields::version());
}

api::openapi::Schema ExpenseDto::inputSchema() {
    using api::openapi::Schema;
    namespace fields = api::openapi::fields;

    const auto share =
        Schema::object("The part of the expense one participant owes")
            .property("participantId", fields::id("Id of a participant of the trip, at most once per expense"))
            .property("shareBasisPoints", Schema::integer("Share of the amount in basis points (2500 is 25 %); the "
                                                          "shares of an expense add up to 10000")
                                              .minimum(1)
                                              .maximum(10000));

    return Schema::object("A new expense, or every field of an expense when replacing it with PUT")
        .property("description", fields::text("What was paid", ExpenseValidator::kMaxDescriptionLength))
        .property("amountCents", fields::amountCents("What was paid"))
        .property("currencyCode", fields::currencyCode())
        .property("paidByParticipantId", fields::id("Id of the participant of the trip who paid"))
        .property("occurredAt", fields::timestamp("When it was paid"))
        .property("shares", Schema::array(share, "Who owes what; the server computes each amountOwedCents")
                                .minItems(1)
                                .maxItems(ExpenseValidator::kMaxShares));
}

} // namespace tripsplit::expenses
