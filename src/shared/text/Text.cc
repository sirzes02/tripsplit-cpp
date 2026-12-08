#include "shared/text/Text.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

namespace tripsplit::shared {

namespace {

constexpr std::string_view kWhitespace = " \t\n\v\f\r";

} // namespace

std::string trim(std::string_view text) {
    const auto first = text.find_first_not_of(kWhitespace);

    if (first == std::string_view::npos) {
        return {};
    }

    const auto last = text.find_last_not_of(kWhitespace);
    return std::string(text.substr(first, last - first + 1));
}

std::size_t characterCount(std::string_view utf8) {
    // In UTF-8, continuation bytes look like 10xxxxxx; every other byte starts a new character
    const auto count = std::ranges::count_if(utf8, [](unsigned char byte) { return (byte & 0xC0) != 0x80; });

    return static_cast<std::size_t>(count);
}

} // namespace tripsplit::shared
