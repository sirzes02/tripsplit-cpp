#include "features/participants/domain/usecases/GetParticipantUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ParticipantRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "support/ParticipantTestData.h"

namespace {

using tripsplit::participants::GetParticipantUseCase;
using tripsplit::participants::ParticipantRepositorySpy;
using tripsplit::participants::testdata::kTripId;
using tripsplit::participants::testdata::makeParticipant;
using tripsplit::shared::NotFoundError;

} // namespace

DROGON_TEST(GetParticipantReturnsStoredParticipant) {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    repository->stubbedParticipants = {makeParticipant("participant-1")};
    const GetParticipantUseCase useCase(repository);

    const auto participant = drogon::sync_wait(useCase.execute(kTripId, "participant-1"));

    CHECK(participant.id == "participant-1");
    CHECK(repository->lastFoundParticipantId == "participant-1");
}

DROGON_TEST(GetParticipantThrowsNotFoundForUnknownId) {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    const GetParticipantUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "missing")), NotFoundError);
}

DROGON_TEST(GetParticipantThrowsNotFoundForParticipantOfAnotherTrip) {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    repository->stubbedParticipants = {makeParticipant("participant-1", "ana@example.com", "trip-2")};
    const GetParticipantUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "participant-1")), NotFoundError);
}
