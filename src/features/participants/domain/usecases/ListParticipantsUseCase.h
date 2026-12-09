#pragma once

#include <memory>
#include <string>

#include "features/participants/domain/models/Participant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "shared/pagination/Page.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::participants {

class ListParticipantsUseCase {
public:
    explicit ListParticipantsUseCase(std::shared_ptr<ParticipantRepository> repository);

    // Throws shared::ValidationError when the requested limit is out of range (see PageRequest) and
    // shared::NotFoundError("trip not found") when the trip does not exist.
    [[nodiscard]] drogon::Task<shared::Page<Participant>> execute(std::string tripId,
                                                                  shared::PageRequest request) const;

private:
    std::shared_ptr<ParticipantRepository> repository_;
};

} // namespace tripsplit::participants
