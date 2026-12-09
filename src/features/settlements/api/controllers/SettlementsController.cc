#include "features/settlements/api/controllers/SettlementsController.h"

#include <memory>
#include <string>
#include <utility>

#include "api/RequestBody.h"
#include "api/Responses.h"
#include "api/concurrency/ETag.h"
#include "api/idempotency/IdempotentRequests.h"
#include "api/pagination/PageJson.h"
#include "api/pagination/PageQuery.h"
#include "features/settlements/api/dto/SettlementDto.h"
#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/usecases/SettlementUseCases.h"

namespace tripsplit::settlements {

SettlementsController::SettlementsController(SettlementUseCases useCases,
                                             std::shared_ptr<api::IdempotentRequests> idempotentRequests)
    : useCases_(std::move(useCases)), idempotentRequests_(std::move(idempotentRequests)) {}

drogon::Task<drogon::HttpResponsePtr> SettlementsController::list(drogon::HttpRequestPtr request,
                                                                  std::string tripId) const {
    const auto page = co_await useCases_.list.execute(std::move(tripId), api::PageQuery::fromRequest(request));
    const auto body = api::PageJson::toJson(
        page, "settlements", [](const Settlement& settlement) { return SettlementDto::toJson(settlement); });

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> SettlementsController::create(drogon::HttpRequestPtr request,
                                                                    std::string tripId) const {
    // With an Idempotency-Key, a retry returns the settlement created the first time instead of a duplicate
    co_return co_await idempotentRequests_->handle(
        request, [this, request, tripId = std::move(tripId)] { return createFromBody(request, tripId); });
}

// A coroutine of its own rather than a coroutine lambda: its parameters are copied into its frame, so nothing it uses
// can go away while it waits.
drogon::Task<drogon::HttpResponsePtr> SettlementsController::createFromBody(drogon::HttpRequestPtr request,
                                                                            std::string tripId) const {
    const Settlement settlement =
        co_await useCases_.create.execute(std::move(tripId), SettlementDto::fromJson(api::requireJsonBody(request)));
    co_return api::makeVersionedResponse(SettlementDto::toJson(settlement), settlement.version, drogon::k201Created);
}

drogon::Task<drogon::HttpResponsePtr> SettlementsController::get(drogon::HttpRequestPtr /*request*/, std::string tripId,
                                                                 std::string settlementId) const {
    const Settlement settlement = co_await useCases_.get.execute(std::move(tripId), std::move(settlementId));
    co_return api::makeVersionedResponse(SettlementDto::toJson(settlement), settlement.version);
}

drogon::Task<drogon::HttpResponsePtr> SettlementsController::update(drogon::HttpRequestPtr request, std::string tripId,
                                                                    std::string settlementId) const {
    const auto expectedVersion = api::ETag::expectedVersion(request);
    const Settlement settlement =
        co_await useCases_.update.execute(std::move(tripId), std::move(settlementId),
                                          SettlementDto::fromJson(api::requireJsonBody(request)), expectedVersion);

    co_return api::makeVersionedResponse(SettlementDto::toJson(settlement), settlement.version);
}

drogon::Task<drogon::HttpResponsePtr> SettlementsController::remove(drogon::HttpRequestPtr request, std::string tripId,
                                                                    std::string settlementId) const {
    co_await useCases_.remove.execute(std::move(tripId), std::move(settlementId), api::ETag::expectedVersion(request));
    co_return api::makeNoContentResponse();
}

} // namespace tripsplit::settlements
