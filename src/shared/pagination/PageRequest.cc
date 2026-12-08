#include "shared/pagination/PageRequest.h"

#include <cstddef>
#include <string>

#include "shared/errors/ValidationError.h"

namespace tripsplit::shared {

std::size_t PageRequest::resolvedLimit() const {
    const int value = limit.value_or(kDefaultLimit);

    if (value < 1 || value > kMaxLimit) {
        throw ValidationError("limit must be between 1 and " + std::to_string(kMaxLimit));
    }

    return static_cast<std::size_t>(value);
}

} // namespace tripsplit::shared
