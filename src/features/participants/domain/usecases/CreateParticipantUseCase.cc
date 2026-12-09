#include "features/participants/domain/usecases/CreateParticipantUseCase.h"

#include <memory>
#include <string>
#include <utility>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "features/participants/domain/validators/ParticipantValidator.h"

namespace tripsplit::participants {

CreateParticipantUseCase::CreateParticipantUseCase(std::shared_ptr<ParticipantRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<Participant> CreateParticipantUseCase::execute(std::string tripId, NewParticipant newParticipant) const {
    NewParticipant participant = ParticipantValidator::validate(std::move(newParticipant));

    co_return co_await repository_->create(std::move(tripId), std::move(participant));
}

} // namespace tripsplit::participants
