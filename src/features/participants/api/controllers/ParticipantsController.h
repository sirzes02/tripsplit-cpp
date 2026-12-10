#pragma once

#include <memory>
#include <string>

#include <drogon/HttpController.h>

#include "api/idempotency/IdempotentRequests.h"
#include "api/openapi/Operation.h"
#include "features/participants/domain/usecases/ParticipantUseCases.h"

namespace tripsplit::participants {

// Participants live under their trip: /api/v1/trips/{tripId}/participants.
class ParticipantsController : public drogon::HttpController<ParticipantsController, false> {
public:
    ParticipantsController(ParticipantUseCases useCases, std::shared_ptr<api::IdempotentRequests> idempotentRequests);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ParticipantsController::list, "/api/v1/trips/{tripId}/participants", drogon::Get);
    ADD_METHOD_TO(ParticipantsController::create, "/api/v1/trips/{tripId}/participants", drogon::Post);
    ADD_METHOD_TO(ParticipantsController::get, "/api/v1/trips/{tripId}/participants/{participantId}", drogon::Get);
    ADD_METHOD_TO(ParticipantsController::update, "/api/v1/trips/{tripId}/participants/{participantId}", drogon::Put);
    ADD_METHOD_TO(ParticipantsController::remove, "/api/v1/trips/{tripId}/participants/{participantId}",
                  drogon::Delete);
    METHOD_LIST_END

    // The OpenAPI description of the routes above (docs/openapi.json); keep it next to METHOD_LIST
    [[nodiscard]] static api::openapi::Tag documentation();

    drogon::Task<drogon::HttpResponsePtr> list(drogon::HttpRequestPtr request, std::string tripId) const;
    drogon::Task<drogon::HttpResponsePtr> create(drogon::HttpRequestPtr request, std::string tripId) const;
    drogon::Task<drogon::HttpResponsePtr> get(drogon::HttpRequestPtr request, std::string tripId,
                                              std::string participantId) const;
    drogon::Task<drogon::HttpResponsePtr> update(drogon::HttpRequestPtr request, std::string tripId,
                                                 std::string participantId) const;
    drogon::Task<drogon::HttpResponsePtr> remove(drogon::HttpRequestPtr request, std::string tripId,
                                                 std::string participantId) const;

private:
    drogon::Task<drogon::HttpResponsePtr> createFromBody(drogon::HttpRequestPtr request, std::string tripId) const;

    ParticipantUseCases useCases_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;
};

} // namespace tripsplit::participants
