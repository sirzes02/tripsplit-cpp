#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"
#include "features/settlements/domain/repositories/SettlementRepository.h"
#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::settlements {

class SettlementRepositorySpy final : public SettlementRepository {
public:
    // Stubbed Data
    std::string stubbedId = "settlement-1";
    std::chrono::sys_seconds stubbedCreatedAt{};
    std::set<std::string> stubbedTripIds{"trip-1"};
    std::vector<Settlement> stubbedSettlements;
    shared::Page<Settlement> stubbedPage;

    // Error Injection
    std::optional<std::runtime_error> errorToThrow;

    // Call Counts
    int createCallCount = 0;
    std::optional<std::string> lastCreateTripId;
    std::optional<NewSettlement> lastCreatedSettlement;
    int tripExistsCallCount = 0;
    int findPageCallCount = 0;
    std::optional<std::string> lastPageTripId;
    std::optional<std::size_t> lastPageLimit;
    std::optional<shared::Cursor> lastPageAfter;
    int findByIdCallCount = 0;
    std::optional<std::string> lastFoundSettlementId;
    int updateCallCount = 0;
    std::optional<std::string> lastUpdatedSettlementId;
    std::optional<NewSettlement> lastUpdateChanges;
    std::optional<std::int64_t> lastUpdateExpectedVersion;
    int removeCallCount = 0;
    std::optional<std::string> lastRemovedSettlementId;
    std::optional<std::int64_t> lastRemoveExpectedVersion;

    // SettlementRepository
    drogon::Task<Settlement> create(std::string tripId, NewSettlement newSettlement) override {
        ++createCallCount;
        lastCreateTripId = tripId;
        lastCreatedSettlement = newSettlement;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        if (!stubbedTripIds.contains(tripId)) {
            throw shared::NotFoundError("trip not found");
        }

        co_return Settlement{
            .id = stubbedId,
            .tripId = std::move(tripId),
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

    drogon::Task<bool> tripExists(std::string tripId) override {
        ++tripExistsCallCount;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedTripIds.contains(tripId);
    }

    drogon::Task<shared::Page<Settlement>> findPage(std::string tripId, std::size_t limit,
                                                    std::optional<shared::Cursor> after) override {
        ++findPageCallCount;
        lastPageTripId = std::move(tripId);
        lastPageLimit = limit;
        lastPageAfter = std::move(after);

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedPage;
    }

    drogon::Task<std::optional<Settlement>> findById(std::string tripId, std::string settlementId) override {
        ++findByIdCallCount;
        lastFoundSettlementId = settlementId;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, settlementId);

        if (match == stubbedSettlements.end()) {
            co_return std::nullopt;
        }

        co_return *match;
    }

    drogon::Task<std::optional<Settlement>> update(std::string tripId, std::string settlementId, NewSettlement changes,
                                                   std::optional<std::int64_t> expectedVersion) override {
        ++updateCallCount;
        lastUpdatedSettlementId = settlementId;
        lastUpdateChanges = changes;
        lastUpdateExpectedVersion = expectedVersion;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, settlementId);

        if (match == stubbedSettlements.end()) {
            co_return std::nullopt;
        }

        throwIfVersionDiffers(*match, expectedVersion);

        match->fromParticipantId = std::move(changes.fromParticipantId);
        match->toParticipantId = std::move(changes.toParticipantId);
        match->amountCents = changes.amountCents;
        match->currencyCode = std::move(changes.currencyCode);
        match->paidAt = changes.paidAt;
        match->note = std::move(changes.note);
        ++match->version;

        co_return *match;
    }

    drogon::Task<bool> remove(std::string tripId, std::string settlementId,
                              std::optional<std::int64_t> expectedVersion) override {
        ++removeCallCount;
        lastRemovedSettlementId = settlementId;
        lastRemoveExpectedVersion = expectedVersion;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = find(tripId, settlementId);

        if (match == stubbedSettlements.end()) {
            co_return false;
        }

        throwIfVersionDiffers(*match, expectedVersion);
        stubbedSettlements.erase(match);

        co_return true;
    }

private:
    std::vector<Settlement>::iterator find(const std::string& tripId, const std::string& settlementId) {
        return std::ranges::find_if(stubbedSettlements, [&](const Settlement& settlement) {
            return settlement.tripId == tripId && settlement.id == settlementId;
        });
    }

    // Same contract as the real repository: a stale expectedVersion is an error
    static void throwIfVersionDiffers(const Settlement& settlement, std::optional<std::int64_t> expectedVersion) {
        if (expectedVersion && settlement.version != *expectedVersion) {
            throw shared::VersionConflictError("version conflict");
        }
    }
};

} // namespace tripsplit::settlements
