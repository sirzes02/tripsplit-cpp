#pragma once

namespace tripsplit::health {

// Whether the service can handle requests: every dependency it needs must be available.
struct Readiness {
    bool databaseReachable = false;

    [[nodiscard]] bool isReady() const { return databaseReachable; }
};

} // namespace tripsplit::health
