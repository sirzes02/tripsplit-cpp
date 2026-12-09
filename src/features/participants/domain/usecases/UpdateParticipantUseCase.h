#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"

namespace tripsplit::participants {

class UpdateParticipantUseCase {
public:
    explicit UpdateParticipantUseCase(std::shared_ptr<ParticipantRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to overwrite whatever is stored.
    [[nodiscard]] drogon::Task<Participant> execute(std::string tripId, std::string participantId,
                                                    NewParticipant changes,
                                                    std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<ParticipantRepository> repository_;
};

} // namespace tripsplit::participants
