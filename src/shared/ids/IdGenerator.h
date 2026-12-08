#pragma once

#include <string>

namespace tripsplit::shared {

// Creates the ids of new entities, behind an interface so the implementation can change (UuidV7Generator in the
// server). Ids sort in creation order, so keyset pagination can break ties between rows created in the same second.
class IdGenerator {
public:
    virtual ~IdGenerator() = default;

    [[nodiscard]] virtual std::string newId() = 0;
};

} // namespace tripsplit::shared
