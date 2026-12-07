#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace tripsplit::shared {

class DomainError : public std::runtime_error {
public:
    DomainError(std::string code, const std::string& message) : std::runtime_error(message), code_(std::move(code)) {}

    [[nodiscard]] const std::string& code() const noexcept { return code_; }

private:
    std::string code_;
};

} // namespace tripsplit::shared
