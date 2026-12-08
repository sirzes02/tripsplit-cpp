#pragma once

#include <cstddef>
#include <string>

namespace tripsplit::shared {

// Checks a text field the validator has already trimmed: it must not be empty and must have at most maxLength
// characters (Unicode code points, not bytes). Throws ValidationError naming the field: "name is required".
void requireText(const std::string& field, const std::string& value, std::size_t maxLength);

} // namespace tripsplit::shared
