#include "shared/ids/UuidV7Generator.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <random>
#include <string>

namespace tripsplit::shared {

namespace {

constexpr std::uint16_t kMaxCounter = 0x0FFF; // 12 bits

std::uint64_t currentUnixMillis() {
    using namespace std::chrono;
    return static_cast<std::uint64_t>(duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
}

} // namespace

UuidV7Generator::UuidV7Generator() : random_(std::random_device{}()) {}

std::string UuidV7Generator::newId() {
    const std::scoped_lock lock(mutex_);
    const auto now = currentUnixMillis();

    if (now > lastMillis_) {
        lastMillis_ = now;
        counter_ = 0;
    } else if (counter_ < kMaxCounter) {
        ++counter_; // same millisecond, or the clock went back: keep counting from the last id
    } else {
        ++lastMillis_; // more than 4096 ids in one millisecond: borrow the next one
        counter_ = 0;
    }

    return format(lastMillis_, counter_, random_());
}

std::string UuidV7Generator::format(std::uint64_t unixMillis, std::uint16_t counter, std::uint64_t random) {
    std::array<std::uint8_t, 16> bytes{};

    for (std::size_t index = 0; index < 6; ++index) {
        bytes[index] = static_cast<std::uint8_t>(unixMillis >> (40 - (8 * index))); // big-endian
    }

    bytes[6] = static_cast<std::uint8_t>(0x70 | ((counter >> 8) & 0x0F)); // version 7
    bytes[7] = static_cast<std::uint8_t>(counter & 0xFF);
    bytes[8] = static_cast<std::uint8_t>(0x80 | ((random >> 56) & 0x3F)); // variant 10

    for (std::size_t index = 9; index < bytes.size(); ++index) {
        bytes[index] = static_cast<std::uint8_t>(random >> (8 * (15 - index)));
    }

    constexpr auto kHexDigits = "0123456789abcdef";
    std::string text;
    text.reserve(36);

    for (std::size_t index = 0; index < bytes.size(); ++index) {
        if (index == 4 || index == 6 || index == 8 || index == 10) {
            text += '-';
        }

        text += kHexDigits[bytes[index] >> 4];
        text += kHexDigits[bytes[index] & 0x0F];
    }

    return text;
}

} // namespace tripsplit::shared
