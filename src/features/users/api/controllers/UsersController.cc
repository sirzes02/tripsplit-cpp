#include "features/users/api/controllers/UsersController.h"

#include <memory>
#include <utility>

#include <drogon/HttpController.h>
#include <json/value.h>

#include "api/concurrency/ETag.h"
#include "api/idempotency/IdempotentRequests.h"
#include "api/pagination/PageJson.h"
#include "api/pagination/PageQuery.h"
#include "features/users/api/dto/UserDto.h"
#include "features/users/domain/models/User.h"
#include "features/users/domain/usecases/CreateUserUseCase.h"
#include "features/users/domain/usecases/DeleteUserUseCase.h"
#include "features/users/domain/usecases/GetUserUseCase.h"
#include "features/users/domain/usecases/ListUsersUseCase.h"
#include "features/users/domain/usecases/UpdateUserUseCase.h"
#include "shared/errors/ValidationError.h"

namespace tripsplit::users {

namespace {

const Json::Value& requireJsonBody(const drogon::HttpRequestPtr& request) {
    const auto& json = request->getJsonObject();

    if (!json) {
        throw shared::ValidationError("body must be valid JSON");
    }

    return *json;
}

// A single user with its ETag, so the client can send it back in If-Match.
drogon::HttpResponsePtr makeUserResponse(const User& user) {
    auto response = drogon::HttpResponse::newHttpJsonResponse(UserDto::toJson(user));
    api::ETag::set(response, user.version);

    return response;
}

} // namespace

UsersController::UsersController(std::shared_ptr<CreateUserUseCase> createUser,
                                 std::shared_ptr<ListUsersUseCase> listUsers, std::shared_ptr<GetUserUseCase> getUser,
                                 std::shared_ptr<UpdateUserUseCase> updateUser,
                                 std::shared_ptr<DeleteUserUseCase> deleteUser,
                                 std::shared_ptr<api::IdempotentRequests> idempotentRequests)
    : createUser_(std::move(createUser)), listUsers_(std::move(listUsers)), getUser_(std::move(getUser)),
      updateUser_(std::move(updateUser)), deleteUser_(std::move(deleteUser)),
      idempotentRequests_(std::move(idempotentRequests)) {}

drogon::Task<drogon::HttpResponsePtr> UsersController::list(drogon::HttpRequestPtr request) {
    const auto page = co_await listUsers_->execute(api::PageQuery::fromRequest(request));
    const auto body = api::PageJson::toJson(page, "users", [](const User& user) { return UserDto::toJson(user); });

    co_return drogon::HttpResponse::newHttpJsonResponse(body);
}

drogon::Task<drogon::HttpResponsePtr> UsersController::create(drogon::HttpRequestPtr request) {
    // With an Idempotency-Key, a retry returns the user created the first time instead of a 409
    co_return co_await idempotentRequests_->handle(request, [this, request]() -> drogon::Task<drogon::HttpResponsePtr> {
        const User user = co_await createUser_->execute(UserDto::fromJson(requireJsonBody(request)));
        auto response = makeUserResponse(user);

        response->setStatusCode(drogon::k201Created);
        co_return response;
    });
}

drogon::Task<drogon::HttpResponsePtr> UsersController::get(drogon::HttpRequestPtr _, std::string userId) {
    const User user = co_await getUser_->execute(std::move(userId));

    co_return makeUserResponse(user);
}

drogon::Task<drogon::HttpResponsePtr> UsersController::update(drogon::HttpRequestPtr request, std::string userId) {
    const auto expectedVersion = api::ETag::expectedVersion(request);
    const User user =
        co_await updateUser_->execute(std::move(userId), UserDto::fromJson(requireJsonBody(request)), expectedVersion);

    co_return makeUserResponse(user);
}

drogon::Task<drogon::HttpResponsePtr> UsersController::remove(drogon::HttpRequestPtr request, std::string userId) {
    co_await deleteUser_->execute(std::move(userId), api::ETag::expectedVersion(request));

    auto response = drogon::HttpResponse::newHttpResponse();
    response->setStatusCode(drogon::k204NoContent);

    co_return response;
}

} // namespace tripsplit::users
