#include "features/participants/api/controllers/ParticipantsController.h"

#include <memory>
#include <string>
#include <utility>

#include "api/RequestBody.h"
#include "api/Responses.h"
#include "api/concurrency/ETag.h"
#include "api/idempotency/IdempotentRequests.h"
#include "api/pagination/PageJson.h"
#include "api/pagination/PageQuery.h"
#include "features/participants/api/dto/ParticipantDto.h"
#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/usecases/ParticipantUseCases.h"

namespace tripsplit::participants {

ParticipantsController::ParticipantsController(ParticipantUseCases useCases,
                                               std::shared_ptr<api::IdempotentRequests> idempotentRequests)
    : useCases_(std::move(useCases)), idempotentRequests_(std::move(idempotentRequests)) {}

drogon::Task<drogon::HttpResponsePtr> ParticipantsController::list(drogon::HttpRequestPtr request,
                                                                   std::string tripId) const {
    const auto page = co_await useCases_.list.execute(std::move(tripId), api::PageQuery::fromRequest(request));
    const auto body = api::PageJson::toJson(
        page, "participants", [](const Participant& participant) { return ParticipantDto::toJson(participant); });

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> ParticipantsController::create(drogon::HttpRequestPtr request,
                                                                     std::string tripId) const {
    // With an Idempotency-Key, a retry returns the participant created the first time instead of a duplicate or a 409
    co_return co_await idempotentRequests_->handle(
        request, [this, request, tripId = std::move(tripId)] { return createFromBody(request, tripId); });
}

// A coroutine of its own rather than a coroutine lambda: its parameters are copied into its frame, so nothing it uses
// can go away while it waits.
drogon::Task<drogon::HttpResponsePtr> ParticipantsController::createFromBody(drogon::HttpRequestPtr request,
                                                                             std::string tripId) const {
    const Participant participant =
        co_await useCases_.create.execute(std::move(tripId), ParticipantDto::fromJson(api::requireJsonBody(request)));
    co_return api::makeVersionedResponse(ParticipantDto::toJson(participant), participant.version, drogon::k201Created);
}

drogon::Task<drogon::HttpResponsePtr> ParticipantsController::get(drogon::HttpRequestPtr /*request*/,
                                                                  std::string tripId, std::string participantId) const {
    const Participant participant = co_await useCases_.get.execute(std::move(tripId), std::move(participantId));
    co_return api::makeVersionedResponse(ParticipantDto::toJson(participant), participant.version);
}

drogon::Task<drogon::HttpResponsePtr> ParticipantsController::update(drogon::HttpRequestPtr request, std::string tripId,
                                                                     std::string participantId) const {
    const auto expectedVersion = api::ETag::expectedVersion(request);
    const Participant participant =
        co_await useCases_.update.execute(std::move(tripId), std::move(participantId),
                                          ParticipantDto::fromJson(api::requireJsonBody(request)), expectedVersion);

    co_return api::makeVersionedResponse(ParticipantDto::toJson(participant), participant.version);
}

drogon::Task<drogon::HttpResponsePtr> ParticipantsController::remove(drogon::HttpRequestPtr request, std::string tripId,
                                                                     std::string participantId) const {
    co_await useCases_.remove.execute(std::move(tripId), std::move(participantId), api::ETag::expectedVersion(request));
    co_return api::makeNoContentResponse();
}

api::openapi::Tag ParticipantsController::documentation() {
    using api::openapi::Operation;
    using api::openapi::Schema;
    const std::string participants = "/api/v1/trips/{tripId}/participants";
    const std::string participant = participants + "/{participantId}";

    return {
        .name = "Participants",
        .description = "The people who take part in a trip and share its expenses",
        .operations =
            {
                Operation::get("listParticipants", participants, "List the participants of a trip")
                    .returnsPage<ParticipantDto>("participants", "Participants, newest first")
                    .fails({drogon::k404NotFound}),
                Operation::post("createParticipant", participants, "Add a participant to a trip")
                    .body<ParticipantDto>()
                    .returns<ParticipantDto>(drogon::k201Created, "The new participant")
                    .versioned()
                    .idempotent()
                    .fails({drogon::k404NotFound, drogon::k409Conflict}),
                Operation::get("getParticipant", participant, "Get a participant")
                    .returns<ParticipantDto>(drogon::k200OK, "The participant")
                    .versioned()
                    .fails({drogon::k404NotFound}),
                Operation::put("updateParticipant", participant, "Replace a participant")
                    .body<ParticipantDto>()
                    .returns<ParticipantDto>(drogon::k200OK, "The participant as it is now")
                    .versioned()
                    .conditional()
                    .fails({drogon::k404NotFound, drogon::k409Conflict}),
                Operation::del("deleteParticipant", participant, "Remove a participant from a trip")
                    .describe("Fails with 409 while an expense or a settlement of the trip names the participant.")
                    .returnsNothing("Removed")
                    .conditional()
                    .fails({drogon::k404NotFound, drogon::k409Conflict}),
            },
    };
}

} // namespace tripsplit::participants
