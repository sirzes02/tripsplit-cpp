#include "features/participants/domain/usecases/CreateParticipantUseCase.h"

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ParticipantRepositorySpy.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "support/ParticipantTestData.h"

namespace {

using tripsplit::participants::CreateParticipantUseCase;
using tripsplit::participants::ParticipantRepositorySpy;
using tripsplit::participants::testdata::kTripId;
using tripsplit::participants::testdata::makeNewParticipant;
using tripsplit::participants::testdata::makeParticipant;
using tripsplit::shared::ConflictError;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;

// SUT Factory

struct Sut {
    std::shared_ptr<ParticipantRepositorySpy> repository;
    CreateParticipantUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<ParticipantRepositorySpy>();

    return Sut{repository, CreateParticipantUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(CreateParticipantReturnsParticipantFromRepository) {
    auto sut = makeSut();
    const auto participant = drogon::sync_wait(sut.useCase.execute(kTripId, makeNewParticipant()));

    CHECK(participant.id == "participant-1");
    CHECK(participant.tripId == kTripId);
    CHECK(participant.name == "Ana");
    CHECK(participant.email == "ana@example.com");
    CHECK(sut.repository->createCallCount == 1);
    CHECK(sut.repository->lastCreateTripId == kTripId);
}

DROGON_TEST(CreateParticipantStoresTrimmedNameAndNormalizedEmail) {
    auto sut = makeSut();
    auto newParticipant = makeNewParticipant("  Ana.Gomez@Example.COM ");
    newParticipant.name = "  Ana  ";

    (void)drogon::sync_wait(sut.useCase.execute(kTripId, newParticipant));

    REQUIRE(sut.repository->lastCreatedParticipant.has_value());
    CHECK(sut.repository->lastCreatedParticipant->name == "Ana");
    CHECK(sut.repository->lastCreatedParticipant->email == "ana.gomez@example.com");
}

DROGON_TEST(CreateParticipantAcceptsMissingOrBlankEmail) {
    for (const std::optional<std::string>& email : {std::optional<std::string>{}, std::optional<std::string>{"  "}}) {
        auto sut = makeSut();

        const auto participant = drogon::sync_wait(sut.useCase.execute(kTripId, makeNewParticipant(email)));

        CHECK(!participant.email.has_value());
    }
}

DROGON_TEST(CreateParticipantRejectsBlankName) {
    auto sut = makeSut();
    auto newParticipant = makeNewParticipant();
    newParticipant.name = "   ";

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, newParticipant)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateParticipantRejectsNameLongerThanLimit) {
    auto sut = makeSut();
    auto newParticipant = makeNewParticipant();
    newParticipant.name = std::string(65, 'a');

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, newParticipant)), ValidationError);
    CHECK(sut.repository->createCallCount == 0);
}

DROGON_TEST(CreateParticipantRejectsInvalidEmails) {
    const std::vector<std::string> invalidEmails{
        "ana",      "ana@",         "@example.com",     "ana@example",
        "ana@.com", "ana@example.", "ana@@example.com", "ana gomez@example.com"};

    for (const auto& email : invalidEmails) {
        auto sut = makeSut();

        CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, makeNewParticipant(email))), ValidationError);
        CHECK(sut.repository->createCallCount == 0);
    }
}

DROGON_TEST(CreateParticipantPropagatesUnknownTrip) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute("missing-trip", makeNewParticipant())), NotFoundError);
}

DROGON_TEST(CreateParticipantPropagatesEmailConflict) {
    auto sut = makeSut();
    sut.repository->stubbedParticipants = {makeParticipant("participant-9", "ana@example.com")};

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, makeNewParticipant("ANA@example.com"))),
                    ConflictError);
}

DROGON_TEST(CreateParticipantPropagatesRepositoryErrors) {
    auto sut = makeSut();
    sut.repository->errorToThrow = std::runtime_error("database is down");

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, makeNewParticipant())), std::runtime_error);
}
