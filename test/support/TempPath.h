#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>

#include <unistd.h>

namespace tripsplit::testsupport {

// A path in the temp folder that no other test uses: <prefix><process id>-<count>-<clock><extension>. ctest runs each
// test in its own process, many at once, so a clock alone can give two of them the same name.
inline std::filesystem::path uniqueTempPath(const std::string& prefix, const std::string& extension = "") {
    static std::atomic<int> count{0};

    return std::filesystem::temp_directory_path() /
           (prefix + std::to_string(getpid()) + "-" + std::to_string(count++) + "-" +
            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + extension);
}

} // namespace tripsplit::testsupport
