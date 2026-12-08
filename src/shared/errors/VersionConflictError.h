#pragma once

#include <string>

#include "shared/errors/DomainError.h"

namespace tripsplit::shared {

// The client changed a resource based on an old version: someone else changed it in between (HTTP 412).
class VersionConflictError : public DomainError {
public:
    explicit VersionConflictError(const std::string& message) : DomainError("version_conflict", message) {}
};

} // namespace tripsplit::shared
