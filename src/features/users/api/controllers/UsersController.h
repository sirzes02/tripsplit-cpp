#pragma once

#include <memory>

#include <drogon/HttpController.h>

#include "api/idempotency/IdempotentRequests.h"
#include "features/users/domain/usecases/CreateUserUseCase.h"
#include "features/users/domain/usecases/DeleteUserUseCase.h"
#include "features/users/domain/usecases/GetUserUseCase.h"
#include "features/users/domain/usecases/ListUsersUseCase.h"
#include "features/users/domain/usecases/UpdateUserUseCase.h"

namespace tripsplit::users {

class UsersController : public drogon::HttpController<UsersController, false> {
public:
    UsersController(std::shared_ptr<CreateUserUseCase> createUser, std::shared_ptr<ListUsersUseCase> listUsers,
                    std::shared_ptr<GetUserUseCase> getUser, std::shared_ptr<UpdateUserUseCase> updateUser,
                    std::shared_ptr<DeleteUserUseCase> deleteUser,
                    std::shared_ptr<api::IdempotentRequests> idempotentRequests);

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
    std::shared_ptr<CreateUserUseCase> createUser_;
    std::shared_ptr<ListUsersUseCase> listUsers_;
    std::shared_ptr<GetUserUseCase> getUser_;
    std::shared_ptr<UpdateUserUseCase> updateUser_;
    std::shared_ptr<DeleteUserUseCase> deleteUser_;
    std::shared_ptr<api::IdempotentRequests> idempotentRequests_;
};

} // namespace tripsplit::users
