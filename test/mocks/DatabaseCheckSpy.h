#pragma once

#include <drogon/utils/coroutine.h>

#include "features/health/domain/checks/DatabaseCheck.h"

namespace tripsplit::health {

class DatabaseCheckSpy final : public DatabaseCheck {
public:
    // Stubbed Data
    bool stubbedReachable = true;

    // Call Counts
    mutable int isReachableCallCount = 0;

    // DatabaseCheck
    drogon::Task<bool> isReachable() const override {
        ++isReachableCallCount;
        co_return stubbedReachable;
    }
};

} // namespace tripsplit::health
