#pragma once

#include <string>

#include "shared/errors/DomainError.h"

namespace tripsplit::shared {

class ValidationError : public DomainError {
public:
    explicit ValidationError(const std::string& message) : DomainError("validation_error", message) {}
};

} // namespace tripsplit::shared
