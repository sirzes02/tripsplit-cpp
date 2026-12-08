#pragma once

#include <cstdint>
#include <mutex>
#include <random>
#include <string>

#include "shared/ids/IdGenerator.h"

namespace tripsplit::shared {

// UUID version 7 (RFC 9562): the first 48 bits are the Unix time in milliseconds, so ids created later compare
// greater, both as bytes and as their lowercase text. Ids created in the same millisecond keep their order with a
// 12-bit counter (RFC 9562, method 1); the remaining 62 bits are random. Thread-safe.
//
// It reads the real clock, not shared::Clock: the order between ids needs milliseconds, and an id carries no business
// meaning that a test would need to fix.
class UuidV7Generator final : public IdGenerator {
public:
    UuidV7Generator();

    [[nodiscard]] std::string newId() override;

    // The text of a UUIDv7 with these parts ("017f22e2-79b0-7cc3-98c4-dc0c0c07398f"): the low 48 bits of unixMillis,
    // the low 12 bits of counter and the low 62 bits of random.
    [[nodiscard]] static std::string format(std::uint64_t unixMillis, std::uint16_t counter, std::uint64_t random);

private:
    std::mutex mutex_;
    std::mt19937_64 random_;
    std::uint64_t lastMillis_ = 0;
    std::uint16_t counter_ = 0;
};

} // namespace tripsplit::shared
