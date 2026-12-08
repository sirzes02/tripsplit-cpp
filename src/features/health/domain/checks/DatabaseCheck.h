#pragma once

#include <drogon/utils/coroutine.h>

namespace tripsplit::health {

// Tells whether the database answers queries. Implementations never throw: a failure means "not reachable".
class DatabaseCheck {
public:
    virtual ~DatabaseCheck() = default;

    [[nodiscard]] virtual drogon::Task<bool> isReachable() const = 0;
};

} // namespace tripsplit::health
