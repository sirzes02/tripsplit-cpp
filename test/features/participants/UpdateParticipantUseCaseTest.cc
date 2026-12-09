#include "features/participants/domain/usecases/UpdateParticipantUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ParticipantRepositorySpy.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/ValidationError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/ParticipantTestData.h"

namespace {

using tripsplit::participants::ParticipantRepositorySpy;
using tripsplit::participants::UpdateParticipantUseCase;
using tripsplit::participants::testdata::kTripId;
using tripsplit::participants::testdata::makeNewParticipant;
using tripsplit::participants::testdata::makeParticipant;
using tripsplit::shared::ConflictError;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::ValidationError;
using tripsplit::shared::VersionConflictError;

// SUT Factory

struct Sut {
    std::shared_ptr<ParticipantRepositorySpy> repository;
    UpdateParticipantUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    repository->stubbedItems = {makeParticipant("participant-1", "ana@example.com"),
                                makeParticipant("participant-2", "luis@example.com")};

    return Sut{.repository = repository, .useCase = UpdateParticipantUseCase(repository)};
}

} // namespace

// execute

DROGON_TEST(UpdateParticipantReturnsUpdatedParticipant) {
    auto sut = makeSut();

    const auto participant =
        drogon::sync_wait(sut.useCase.execute(kTripId, "participant-1", makeNewParticipant("Ana.New@Example.com"), 1));

    CHECK(participant.id == "participant-1");
    CHECK(participant.email == "ana.new@example.com");
    CHECK(participant.version == 2);
    CHECK(sut.repository->lastUpdateExpectedVersion == 1);
}

DROGON_TEST(UpdateParticipantKeepsOwnEmail) {
    auto sut = makeSut();

    CHECK_NOTHROW(drogon::sync_wait(
        sut.useCase.execute(kTripId, "participant-1", makeNewParticipant("ana@example.com"), std::nullopt)));
}

DROGON_TEST(UpdateParticipantCanRemoveEmail) {
    auto sut = makeSut();

    const auto participant = drogon::sync_wait(
        sut.useCase.execute(kTripId, "participant-1", makeNewParticipant(std::nullopt), std::nullopt));

    CHECK(!participant.email.has_value());
}

DROGON_TEST(UpdateParticipantThrowsNotFoundForUnknownId) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "missing", makeNewParticipant(), std::nullopt)),
                    NotFoundError);
}

DROGON_TEST(UpdateParticipantRejectsInvalidChangesWithoutCallingRepository) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "participant-1", makeNewParticipant("not-an-email"),
                                                          std::nullopt)),
                    ValidationError);
    CHECK(sut.repository->updateCallCount == 0);
}

DROGON_TEST(UpdateParticipantPropagatesVersionConflict) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "participant-1", makeNewParticipant(), 7)),
                    VersionConflictError);
}

DROGON_TEST(UpdateParticipantPropagatesEmailTakenInTheTrip) {
    auto sut = makeSut();

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(kTripId, "participant-1",
                                                          makeNewParticipant("luis@example.com"), std::nullopt)),
                    ConflictError);
}
