#pragma once

#include <memory>
#include <string>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"

namespace tripsplit::participants {

class CreateParticipantUseCase {
public:
    explicit CreateParticipantUseCase(std::shared_ptr<ParticipantRepository> repository);

    // Throws shared::NotFoundError("trip not found") when the trip does not exist.
    [[nodiscard]] drogon::Task<Participant> execute(std::string tripId, NewParticipant newParticipant) const;

private:
    std::shared_ptr<ParticipantRepository> repository_;
};

} // namespace tripsplit::participants
