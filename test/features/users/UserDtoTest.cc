#include "features/users/api/dto/UserDto.h"

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/errors/ValidationError.h"
#include "support/UserTestData.h"

namespace {

using tripsplit::shared::ValidationError;
using tripsplit::users::UserDto;
using tripsplit::users::testdata::makeUser;

} // namespace

DROGON_TEST(UserDtoFromJsonReadsFields) {
    Json::Value json;
    json["name"] = "Ana";
    json["email"] = "ana@example.com";

    const auto newUser = UserDto::fromJson(json);

    CHECK(newUser.name == "Ana");
    CHECK(newUser.email == "ana@example.com");
}

DROGON_TEST(UserDtoFromJsonRejectsNonObject) {
    CHECK_THROWS_AS((void)UserDto::fromJson(Json::Value(Json::arrayValue)), ValidationError);
}

DROGON_TEST(UserDtoFromJsonRejectsMissingOrNonStringEmail) {
    Json::Value json;
    json["name"] = "Ana";
    CHECK_THROWS_AS((void)UserDto::fromJson(json), ValidationError);

    json["email"] = 42;
    CHECK_THROWS_AS((void)UserDto::fromJson(json), ValidationError);
}

DROGON_TEST(UserDtoToJsonWritesAllFields) {
    const auto json = UserDto::toJson(makeUser("user-1"));

    CHECK(json["id"].asString() == "user-1");
    CHECK(json["name"].asString() == "Ana");
    CHECK(json["email"].asString() == "ana@example.com");
    CHECK(json["createdAt"].isString());
    CHECK(json["updatedAt"].isString());
    CHECK(json["version"].asInt64() == 1);
}
