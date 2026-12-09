#pragma once

#include <chrono>
#include <string>
#include <utility>

#include "features/settlements/domain/models/NewSettlement.h"
#include "features/settlements/domain/models/Settlement.h"

namespace tripsplit::settlements::testdata {

inline constexpr auto kTripId = "trip-1";
inline constexpr auto kAnaId = "participant-ana";
inline constexpr auto kLuisId = "participant-luis";

// 2027-01-12T18:00:00Z
inline constexpr std::chrono::sys_seconds kPaidAt =
    std::chrono::sys_days{std::chrono::year{2027} / 1 / 12} + std::chrono::hours{18};

// Luis paid Ana 50.00 COP, as SettlementValidator leaves it
inline NewSettlement makeNewSettlement() {
    return NewSettlement{.fromParticipantId = kLuisId,
                         .toParticipantId = kAnaId,
                         .amountCents = 5000,
                         .currencyCode = "COP",
                         .paidAt = kPaidAt,
                         .note = "Dinner"};
}

inline Settlement makeSettlement(std::string id, std::string tripId = kTripId) {
    NewSettlement data = makeNewSettlement();

    return Settlement{
        .id = std::move(id),
        .tripId = std::move(tripId),
        .fromParticipantId = std::move(data.fromParticipantId),
        .toParticipantId = std::move(data.toParticipantId),
        .amountCents = data.amountCents,
        .currencyCode = std::move(data.currencyCode),
        .paidAt = data.paidAt,
        .note = std::move(data.note),
        .createdAt = {},
        .updatedAt = {},
        .version = 1,
    };
}

} // namespace tripsplit::settlements::testdata
