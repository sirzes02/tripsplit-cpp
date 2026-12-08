#include "features/users/domain/validators/UserValidator.h"

#include <cstddef>
#include <string>

#include <drogon/drogon_test.h>

#include "shared/errors/ValidationError.h"
#include "support/UserTestData.h"

namespace {

using tripsplit::shared::ValidationError;
using tripsplit::users::UserValidator;
using tripsplit::users::testdata::makeNewUser;

// The message of the ValidationError thrown by validate, or "" if it does not throw.
std::string validateError(const std::string& email) {
    try {
        (void)UserValidator::validate(makeNewUser(email));
    } catch (const ValidationError& error) {
        return error.what();
    }

    return "";
}

} // namespace

// Normalization

DROGON_TEST(UserValidatorTrimsName) {
    auto newUser = makeNewUser();
    newUser.name = "  Ana María\t";

    CHECK(UserValidator::validate(newUser).name == "Ana María");
}

DROGON_TEST(UserValidatorTrimsAndLowercasesEmail) {
    CHECK(UserValidator::validate(makeNewUser("  Ana.Gomez@Example.COM \n")).email == "ana.gomez@example.com");
}

// Name

DROGON_TEST(UserValidatorRejectsBlankName) {
    auto newUser = makeNewUser();
    newUser.name = " \t ";

    CHECK_THROWS_AS((void)UserValidator::validate(newUser), ValidationError);
}

DROGON_TEST(UserValidatorRejectsNameLongerThanMax) {
    auto newUser = makeNewUser();
    newUser.name = std::string(UserValidator::kMaxNameLength + 1, 'a');

    CHECK_THROWS_AS((void)UserValidator::validate(newUser), ValidationError);
}

// Email

DROGON_TEST(UserValidatorAcceptsValidEmails) {
    CHECK(validateError("ana@example.com").empty());
    CHECK(validateError("ana+trips@mail.example.co").empty());
}

DROGON_TEST(UserValidatorRejectsBlankEmail) {
    CHECK(validateError("   ") == "email is required");
}

DROGON_TEST(UserValidatorRejectsMalformedEmails) {
    const std::string expected = "email must be a valid email address";

    CHECK(validateError("ana.example.com") == expected); // no @
    CHECK(validateError("@example.com") == expected);    // nothing before @
    CHECK(validateError("ana@@example.com") == expected);
    CHECK(validateError("ana@ex@ample.com") == expected); // two @
    CHECK(validateError("ana@example") == expected);      // no dot in the domain
    CHECK(validateError("ana@.example.com") == expected); // domain starts with a dot
    CHECK(validateError("ana@example.") == expected);     // domain ends with a dot
    CHECK(validateError("ana gomez@example.com") == expected);
}

DROGON_TEST(UserValidatorAcceptsEmailOfMaxLength) {
    const std::string domain = "@example.com";
    const std::string email = std::string(UserValidator::kMaxEmailLength - domain.size(), 'a') + domain;

    CHECK(validateError(email).empty());
}

DROGON_TEST(UserValidatorRejectsEmailLongerThanMax) {
    const std::string domain = "@example.com";
    const std::string email = std::string(UserValidator::kMaxEmailLength - domain.size() + 1, 'a') + domain;

    CHECK(validateError(email) ==
          "email must be at most " + std::to_string(UserValidator::kMaxEmailLength) + " characters");
}
