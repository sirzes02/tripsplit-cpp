#include "features/participants/domain/usecases/UpdateParticipantUseCase.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "features/participants/domain/models/NewParticipant.h"
#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "features/participants/domain/validators/ParticipantValidator.h"
#include "shared/errors/NotFoundError.h"

namespace tripsplit::participants {

UpdateParticipantUseCase::UpdateParticipantUseCase(std::shared_ptr<ParticipantRepository> repository)
    : repository_(std::move(repository)) {}

drogon::Task<Participant> UpdateParticipantUseCase::execute(std::string tripId, std::string participantId,
                                                            NewParticipant changes,
                                                            std::optional<std::int64_t> expectedVersion) const {
    NewParticipant validChanges = ParticipantValidator::validate(std::move(changes));
    auto participant = co_await repository_->update(std::move(tripId), std::move(participantId),
                                                    std::move(validChanges), expectedVersion);

    if (!participant) {
        throw shared::NotFoundError("participant not found");
    }

    co_return std::move(*participant);
}

} // namespace tripsplit::participants
