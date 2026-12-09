#include "features/participants/domain/usecases/ListParticipantsUseCase.h"

#include <memory>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/ParticipantRepositorySpy.h"
#include "shared/errors/NotFoundError.h"
#include "support/ParticipantTestData.h"

namespace {

using tripsplit::participants::ListParticipantsUseCase;
using tripsplit::participants::ParticipantRepositorySpy;
using tripsplit::participants::testdata::kTripId;
using tripsplit::participants::testdata::makeParticipant;
using tripsplit::shared::NotFoundError;
using tripsplit::shared::PageRequest;

} // namespace

DROGON_TEST(ListParticipantsReturnsPageOfTheTrip) {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    repository->stubbedPage.items = {makeParticipant("participant-1"),
                                     makeParticipant("participant-2", "luis@example.com")};
    const ListParticipantsUseCase useCase(repository);

    const auto page = drogon::sync_wait(useCase.execute(kTripId, PageRequest{}));

    CHECK(page.items.size() == 2);
    CHECK(repository->findPageCallCount == 1);
    CHECK(repository->lastPageTripId == kTripId);
    CHECK(repository->lastPageLimit.has_value());
}

DROGON_TEST(ListParticipantsThrowsNotFoundForUnknownTrip) {
    auto repository = std::make_shared<ParticipantRepositorySpy>();
    const ListParticipantsUseCase useCase(repository);

    CHECK_THROWS_AS(drogon::sync_wait(useCase.execute("missing-trip", PageRequest{})), NotFoundError);
    CHECK(repository->findPageCallCount == 0);
}
