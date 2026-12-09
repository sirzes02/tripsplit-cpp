#include "features/participants/domain/usecases/GetParticipantUseCase.h"

#include <memory>
#include <string>
#include <utility>

#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::participants {

GetParticipantUseCase::GetParticipantUseCase(std::shared_ptr<ParticipantRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<Participant> GetParticipantUseCase::execute(std::string tripId, std::string participantId) const {
    auto participant = co_await repository_->findById(std::move(tripId), std::move(participantId));

    if (!participant) {
        throw shared::NotFoundError("participant not found");
    }

    co_return std::move(*participant);
}

} // namespace tripsplit::participants
