#include "api/ExceptionHandler.h"

#include <exception>
#include <stdexcept>
#include <string>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/errors/ConflictError.h"
#include "shared/errors/DomainError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/json/JsonText.h"

namespace {

struct HandledError {
    drogon::HttpStatusCode status = drogon::kUnknown;
    std::string code;
    std::string message;
};

// What handleException sends back for this exception.
HandledError handle(const std::exception& exception) {
    drogon::HttpResponsePtr response;
    tripsplit::api::handleException(exception, drogon::HttpRequest::newHttpRequest(),
                                    [&response](const drogon::HttpResponsePtr& sent) { response = sent; });

    const auto body = tripsplit::shared::parseJson(response->body()).value_or(Json::Value());

    return HandledError{
        .status = response->statusCode(),
        .code = body["error"]["code"].asString(),
        .message = body["error"]["message"].asString(),
    };
}

} // namespace

DROGON_TEST(ExceptionHandlerMapsValidationErrorTo400) {
    const auto error = handle(tripsplit::shared::ValidationError("name is required"));

    CHECK(error.status == drogon::k400BadRequest);
    CHECK(error.code == "validation_error");
    CHECK(error.message == "name is required");
}

DROGON_TEST(ExceptionHandlerMapsNotFoundErrorTo404) {
    const auto error = handle(tripsplit::shared::NotFoundError("trip not found"));

    CHECK(error.status == drogon::k404NotFound);
    CHECK(error.code == "not_found");
    CHECK(error.message == "trip not found");
}

DROGON_TEST(ExceptionHandlerMapsConflictErrorTo409) {
    const auto error = handle(tripsplit::shared::ConflictError("email is already used by another participant"));

    CHECK(error.status == drogon::k409Conflict);
    CHECK(error.code == "conflict");
}

DROGON_TEST(ExceptionHandlerMapsVersionConflictErrorTo412) {
    const auto error = handle(tripsplit::shared::VersionConflictError("trip was changed by someone else"));

    CHECK(error.status == drogon::k412PreconditionFailed);
    CHECK(error.code == "version_conflict");
}

DROGON_TEST(ExceptionHandlerHidesUnexpectedErrors) {
    const auto error = handle(std::runtime_error("UNIQUE constraint failed: secret_table.secret_column"));

    CHECK(error.status == drogon::k500InternalServerError);
    CHECK(error.code == "internal_error");
    CHECK(error.message == "something went wrong");
    CHECK(error.message.find("secret") == std::string::npos); // database details are only logged
}

DROGON_TEST(ExceptionHandlerHidesDomainErrorsWithUnknownCode) {
    const auto error = handle(tripsplit::shared::DomainError("not_mapped", "a code missing from the status table"));

    CHECK(error.status == drogon::k500InternalServerError);
    CHECK(error.code == "internal_error");
}
