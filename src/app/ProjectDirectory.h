#pragma once

#include <filesystem>
#include <optional>

namespace tripsplit::app {

// The server reads config.json, db/migrations/ and data/ relative to the folder it runs from. Development builds also
// know the project folder (TRIPSPLIT_PROJECT_DIR, CMakeLists.txt), so an IDE that starts the binary from
// build/<preset>/ still works. Returns the folder to move to: projectDirectory when the current folder has no
// configFile and projectDirectory has it; otherwise std::nullopt, and the server stays where it is.
[[nodiscard]] std::optional<std::filesystem::path> projectDirectoryToUse(const std::filesystem::path& currentDirectory,
                                                                         const std::filesystem::path& configFile,
                                                                         const std::filesystem::path& projectDirectory);

} // namespace tripsplit::app
