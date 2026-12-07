#pragma once

#include "shared/errors/DomainError.h"

namespace tripsplit::shared {

class NotFoundError : public DomainError {
public:
    explicit NotFoundError(const std::string& message) : DomainError("not_found", message) {}
};

} // namespace tripsplit::shared
