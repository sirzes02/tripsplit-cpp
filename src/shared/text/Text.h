#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace tripsplit::shared {

// Removes leading and trailing ASCII whitespace.
[[nodiscard]] std::string trim(std::string_view text);

// Number of characters (Unicode code points) in a UTF-8 string: "Bogotá" has 6, although it takes 7 bytes.
[[nodiscard]] std::size_t characterCount(std::string_view utf8);

} // namespace tripsplit::shared
