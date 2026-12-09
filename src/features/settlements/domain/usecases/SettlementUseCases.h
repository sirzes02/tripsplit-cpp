#pragma once

#include <memory>

#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "features/settlements/domain/usecases/CreateSettlementUseCase.h"
#include "features/settlements/domain/usecases/DeleteSettlementUseCase.h"
#include "features/settlements/domain/usecases/GetSettlementUseCase.h"
#include "features/settlements/domain/usecases/ListSettlementsUseCase.h"
#include "features/settlements/domain/usecases/UpdateSettlementUseCase.h"

namespace tripsplit::settlements {

// The use cases of the settlements feature, all built on one repository. AppDependencies builds it once and
// SettlementsController receives it whole, so a new use case does not grow every constructor in between.
struct SettlementUseCases {
    explicit SettlementUseCases(const std::shared_ptr<SettlementRepository>& repository)
        : create(repository), list(repository), get(repository), update(repository), remove(repository) {}

    CreateSettlementUseCase create;
    ListSettlementsUseCase list;
    GetSettlementUseCase get;
    UpdateSettlementUseCase update;
    DeleteSettlementUseCase remove;
};

} // namespace tripsplit::settlements
