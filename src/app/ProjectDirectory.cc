#include "app/ProjectDirectory.h"

namespace tripsplit::app {

std::optional<std::filesystem::path> projectDirectoryToUse(const std::filesystem::path& currentDirectory,
                                                           const std::filesystem::path& configFile,
                                                           const std::filesystem::path& projectDirectory) {
    if (std::filesystem::exists(currentDirectory / configFile) ||
        !std::filesystem::exists(projectDirectory / configFile)) {
        return std::nullopt;
    }

    return projectDirectory;
}

} // namespace tripsplit::app
