#include "features/users/api/controllers/UsersController.h"

#include <memory>
#include <string>
#include <utility>

#include "api/RequestBody.h"
#include "api/Responses.h"
#include "api/concurrency/ETag.h"
#include "api/idempotency/IdempotentRequests.h"
#include "api/pagination/PageJson.h"
#include "api/pagination/PageQuery.h"
#include "features/users/api/dto/UserDto.h"
#include "features/users/domain/models/User.h"
#include "features/users/domain/usecases/UserUseCases.h"

namespace tripsplit::users {

UsersController::UsersController(UserUseCases useCases, std::shared_ptr<api::IdempotentRequests> idempotentRequests)
    : useCases_(std::move(useCases)), idempotentRequests_(std::move(idempotentRequests)) {}

drogon::Task<drogon::HttpResponsePtr> UsersController::list(drogon::HttpRequestPtr request) {
    const auto page = co_await useCases_.list.execute(api::PageQuery::fromRequest(request));
    const auto body = api::PageJson::toJson(page, "users", [](const User& user) { return UserDto::toJson(user); });

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> UsersController::create(drogon::HttpRequestPtr request) {
    // With an Idempotency-Key, a retry returns the user created the first time instead of a 409
    co_return co_await idempotentRequests_->handle(request, [this, request]() -> drogon::Task<drogon::HttpResponsePtr> {
        const User user = co_await useCases_.create.execute(UserDto::fromJson(api::requireJsonBody(request)));
        co_return api::makeVersionedResponse(UserDto::toJson(user), user.version, drogon::k201Created);
    });
}

drogon::Task<drogon::HttpResponsePtr> UsersController::get(drogon::HttpRequestPtr /*request*/, std::string userId) {
    const User user = co_await useCases_.get.execute(std::move(userId));
    co_return api::makeVersionedResponse(UserDto::toJson(user), user.version);
}

drogon::Task<drogon::HttpResponsePtr> UsersController::update(drogon::HttpRequestPtr request, std::string userId) {
    const auto expectedVersion = api::ETag::expectedVersion(request);
    const User user = co_await useCases_.update.execute(
        std::move(userId), UserDto::fromJson(api::requireJsonBody(request)), expectedVersion);

    co_return api::makeVersionedResponse(UserDto::toJson(user), user.version);
}

drogon::Task<drogon::HttpResponsePtr> UsersController::remove(drogon::HttpRequestPtr request, std::string userId) {
    co_await useCases_.remove.execute(std::move(userId), api::ETag::expectedVersion(request));
    co_return api::makeNoContentResponse();
}

} // namespace tripsplit::users
