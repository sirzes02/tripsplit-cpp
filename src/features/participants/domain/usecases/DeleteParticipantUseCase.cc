#include "features/participants/domain/usecases/DeleteParticipantUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::participants {

DeleteParticipantUseCase::DeleteParticipantUseCase(std::shared_ptr<ParticipantRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<> DeleteParticipantUseCase::execute(std::string tripId, std::string participantId,
                                                 std::optional<std::int64_t> expectedVersion) const {
    const bool removed = co_await repository_->remove(std::move(tripId), std::move(participantId), expectedVersion);

    if (!removed) {
        throw shared::NotFoundError("participant not found");
    }
}

} // namespace tripsplit::participants
