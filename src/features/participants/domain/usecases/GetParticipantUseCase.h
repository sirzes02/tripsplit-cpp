#pragma once

#include <memory>
#include <string>

#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"

namespace tripsplit::participants {

class GetParticipantUseCase {
public:
    explicit GetParticipantUseCase(std::shared_ptr<ParticipantRepository> repository);

    [[nodiscard]] drogon::Task<Participant> execute(std::string tripId, std::string participantId) const;

private:
    std::shared_ptr<ParticipantRepository> repository_;
};

} // namespace tripsplit::participants
