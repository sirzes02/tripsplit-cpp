#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "features/participants/domain/repositories/ParticipantRepository.h"

namespace tripsplit::participants {

class DeleteParticipantUseCase {
public:
    explicit DeleteParticipantUseCase(std::shared_ptr<ParticipantRepository> repository);

    // expectedVersion: the version the client last saw (If-Match), or nullopt to delete whatever is stored.
    [[nodiscard]] drogon::Task<> execute(std::string tripId, std::string participantId,
                                         std::optional<std::int64_t> expectedVersion) const;

private:
    std::shared_ptr<ParticipantRepository> repository_;
};

} // namespace tripsplit::participants
