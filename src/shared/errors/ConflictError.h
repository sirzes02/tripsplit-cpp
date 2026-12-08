#pragma once

#include <string>

#include "shared/errors/DomainError.h"

namespace tripsplit::shared {

// The request clashes with data that already exists, such as an email another user has (HTTP 409).
class ConflictError : public DomainError {
public:
    explicit ConflictError(const std::string& message) : DomainError("conflict", message) {}
};

} // namespace tripsplit::shared
