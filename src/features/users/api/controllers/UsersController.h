#pragma once

#include <memory>
#include <string>

#include <drogon/HttpController.h>

#include "api/idempotency/IdempotentRequests.h"
#include "features/users/domain/usecases/UserUseCases.h"

namespace tripsplit::users {

class UsersController : public drogon::HttpController<UsersController, false> {
public:
    UsersController(UserUseCases useCases, std::shared_ptr<api::IdempotentRequests> idempotentRequests);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(UsersController::list, "/api/v1/users", drogon::Get);
    ADD_METHOD_TO(UsersController::create, "/api/v1/users", drogon::Post);
    ADD_METHOD_TO(UsersController::get, "/api/v1/users/{userId}", drogon::Get);
    ADD_METHOD_TO(UsersController::update, "/api/v1/users/{userId}", drogon::Put);
    ADD_METHOD_TO(UsersController::remove, "/api/v1/users/{userId}", drogon::Delete);
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> list(drogon::HttpRequestPtr request);
    drogon::Task<drogon::HttpResponsePtr> create(drogon::HttpRequestPtr request);
    drogon::Task<drogon::HttpResponsePtr> get(drogon::HttpRequestPtr request, std::string userId);
    drogon::Task<drogon::HttpResponsePtr> update(drogon::HttpRequestPtr request, std::string userId);
    drogon::Task<drogon::HttpResponsePtr> remove(drogon::HttpRequestPtr request, std::string userId);

private:
    UserUseCases useCases_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;
};

} // namespace tripsplit::users
