#include "features/participants/domain/validators/ParticipantValidator.h"

#include <optional>
#include <string>

#include <drogon/drogon_test.h>

#include "shared/errors/ValidationError.h"
#include "support/ParticipantTestData.h"

namespace {

using tripsplit::participants::ParticipantValidator;
using tripsplit::participants::testdata::makeNewParticipant;
using tripsplit::shared::ValidationError;

// The message of the ValidationError thrown by validate, or "" if it does not throw.
std::string validateError(const std::string& email) {
    try {
        (void)ParticipantValidator::validate(makeNewParticipant(email));
    } catch (const ValidationError& error) {
        return error.what();
    }

    return "";
}

} // namespace

// Normalization

DROGON_TEST(ParticipantValidatorTrimsName) {
    auto newParticipant = makeNewParticipant();
    newParticipant.name = "  Ana María\t";

    CHECK(ParticipantValidator::validate(newParticipant).name == "Ana María");
}

DROGON_TEST(ParticipantValidatorTrimsAndLowercasesEmail) {
    CHECK(ParticipantValidator::validate(makeNewParticipant("  Ana.Gomez@Example.COM \n")).email ==
          "ana.gomez@example.com");
}

// Name

DROGON_TEST(ParticipantValidatorRejectsBlankName) {
    auto newParticipant = makeNewParticipant();
    newParticipant.name = " \t ";

    CHECK_THROWS_AS((void)ParticipantValidator::validate(newParticipant), ValidationError);
}

DROGON_TEST(ParticipantValidatorRejectsNameLongerThanMax) {
    auto newParticipant = makeNewParticipant();
    newParticipant.name = std::string(ParticipantValidator::kMaxNameLength + 1, 'a');

    CHECK_THROWS_AS((void)ParticipantValidator::validate(newParticipant), ValidationError);
}

// Email

DROGON_TEST(ParticipantValidatorAcceptsMissingEmail) {
    CHECK(!ParticipantValidator::validate(makeNewParticipant(std::nullopt)).email.has_value());
}

DROGON_TEST(ParticipantValidatorTreatsBlankEmailAsMissing) {
    CHECK(!ParticipantValidator::validate(makeNewParticipant("   ")).email.has_value());
    CHECK(!ParticipantValidator::validate(makeNewParticipant("")).email.has_value());
}

DROGON_TEST(ParticipantValidatorAcceptsValidEmails) {
    CHECK(validateError("ana@example.com").empty());
    CHECK(validateError("ana+trips@mail.example.co").empty());
}

DROGON_TEST(ParticipantValidatorRejectsMalformedEmails) {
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

DROGON_TEST(ParticipantValidatorAcceptsEmailOfMaxLength) {
    const std::string domain = "@example.com";
    const std::string email = std::string(ParticipantValidator::kMaxEmailLength - domain.size(), 'a') + domain;

    CHECK(validateError(email).empty());
}

DROGON_TEST(ParticipantValidatorRejectsEmailLongerThanMax) {
    const std::string domain = "@example.com";
    const std::string email = std::string(ParticipantValidator::kMaxEmailLength - domain.size() + 1, 'a') + domain;

    CHECK(validateError(email) ==
          "email must be at most " + std::to_string(ParticipantValidator::kMaxEmailLength) + " characters");
}
