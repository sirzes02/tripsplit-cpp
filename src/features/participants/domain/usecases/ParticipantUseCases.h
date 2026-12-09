#pragma once

#include <memory>

#include "features/participants/domain/repositories/ParticipantRepository.h"
#include "features/participants/domain/usecases/CreateParticipantUseCase.h"
#include "features/participants/domain/usecases/DeleteParticipantUseCase.h"
#include "features/participants/domain/usecases/GetParticipantUseCase.h"
#include "features/participants/domain/usecases/ListParticipantsUseCase.h"
#include "features/participants/domain/usecases/UpdateParticipantUseCase.h"

namespace tripsplit::participants {

// The use cases of the participants feature, all built on one repository. AppDependencies builds it once and
// ParticipantsController receives it whole, so a new use case does not grow every constructor in between.
struct ParticipantUseCases {
    explicit ParticipantUseCases(const std::shared_ptr<ParticipantRepository>& repository)
        : create(repository), list(repository), get(repository), update(repository), remove(repository) {}

    CreateParticipantUseCase create;
    ListParticipantsUseCase list;
    GetParticipantUseCase get;
    UpdateParticipantUseCase update;
    DeleteParticipantUseCase remove;
};

} // namespace tripsplit::participants
