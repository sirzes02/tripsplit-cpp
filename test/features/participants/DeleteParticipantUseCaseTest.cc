#include "features/participants/domain/usecases/DeleteParticipantUseCase.h"

#include <memory>
#include <optional>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ParticipantRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "support/ParticipantTestData.h"

namespace {

using tripsplit::participants::DeleteParticipantUseCase;
using tripsplit::participants::ParticipantRepositorySpy;
using tripsplit::participants::testdata::kTripId;
using tripsplit::participants::testdata::makeParticipant;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::VersionConflictError;

} // namespace

DROGON_TEST(DeleteParticipantRemovesStoredParticipant) {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    repository->stubbedParticipants = {makeParticipant("participant-1")};
    const DeleteParticipantUseCase useCase(repository);

    CHECK_NOTHROW(drogon::sync_wait(useCase.execute(kTripId, "participant-1", 1)));
    CHECK(repository->stubbedParticipants.empty());
    CHECK(repository->lastRemoveExpectedVersion == 1);
}

DROGON_TEST(DeleteParticipantThrowsNotFoundForUnknownId) {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    const DeleteParticipantUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "missing", std::nullopt)), NotFoundError);
}

DROGON_TEST(DeleteParticipantPropagatesVersionConflict) {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    repository->stubbedParticipants = {makeParticipant("participant-1")};
    const DeleteParticipantUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute(kTripId, "participant-1", 3)), VersionConflictError);
    CHECK(repository->stubbedParticipants.size() == 1);
}
