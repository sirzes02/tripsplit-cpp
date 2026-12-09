#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "mocks/RepositorySpyBase.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::settlements {

class SettlementRepositorySpy final : public SettlementRepository,
                                      public testsupport::RepositorySpyBase<Settlement, NewSettlement> {
public:
    SettlementRepositorySpy() : RepositorySpyBase("settlement-1") {}

    // SettlementRepository
    drogon::Task<Settlement> create(std::string tripId, NewSettlement newSettlement) override {
        co_return recordCreate(std::move(tripId), std::move(newSettlement));
    }

    drogon::Task<bool> tripExists(std::string tripId) override { co_return recordTripExists(tripId); }

    drogon::Task<shared::Page<Settlement>> findPage(std::string tripId, std::size_t limit,
                                                    std::optional<shared::Cursor> after) override {
        co_return recordFindPage(std::move(tripId), limit, std::move(after));
    }

    drogon::Task<std::optional<Settlement>> findById(std::string tripId, std::string settlementId) override {
        co_return recordFindById(tripId, settlementId);
    }

    drogon::Task<std::optional<Settlement>> update(std::string tripId, std::string settlementId, NewSettlement changes,
                                                   std::optional<std::int64_t> expectedVersion) override {
        co_return recordUpdate(tripId, settlementId, std::move(changes), expectedVersion);
    }

    drogon::Task<bool> remove(std::string tripId, std::string settlementId,
                              std::optional<std::int64_t> expectedVersion) override {
        co_return recordRemove(tripId, settlementId, expectedVersion);
    }

protected:
    Settlement makeEntity(const TripId& tripId, NewSettlement newSettlement) const override {
        return Settlement{
            .id = stubbedId,
            .tripId = tripId.value_or(""),
            .fromParticipantId = std::move(newSettlement.fromParticipantId),
            .toParticipantId = std::move(newSettlement.toParticipantId),
            .amountCents = newSettlement.amountCents,
            .currencyCode = std::move(newSettlement.currencyCode),
            .paidAt = newSettlement.paidAt,
            .note = std::move(newSettlement.note),
            .createdAt = stubbedCreatedAt,
            .updatedAt = stubbedCreatedAt,
            .version = 1,
        };
    }

    void applyChanges(Settlement& settlement, NewSettlement changes) const override {
        settlement.fromParticipantId = std::move(changes.fromParticipantId);
        settlement.toParticipantId = std::move(changes.toParticipantId);
        settlement.amountCents = changes.amountCents;
        settlement.currencyCode = std::move(changes.currencyCode);
        settlement.paidAt = changes.paidAt;
        settlement.note = std::move(changes.note);
    }
};

} // namespace tripsplit::settlements
