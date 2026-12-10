#include "app/ProjectDirectory.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include <drogon/drogon_test.h>

#include "support/TempPath.h"

namespace {

using tripsplit::app::projectDirectoryToUse;

// A project folder with config.json and a build folder inside it, deleted when the test ends
struct TempProject {
    std::filesystem::path root = tripsplit::testsupport::uniqueTempPath("tripsplit-project-");
    std::filesystem::path buildDirectory = root / "build" / "dev";

    TempProject() {
        std::filesystem::create_directories(buildDirectory);
        std::ofstream(root / "config.json") << "{}";
    }
    ~TempProject() { std::filesystem::remove_all(root); }

    TempProject(const TempProject&) = delete;
    TempProject& operator=(const TempProject&) = delete;
    TempProject(TempProject&&) = delete;
    TempProject& operator=(TempProject&&) = delete;
};

} // namespace

DROGON_TEST(ProjectDirectoryStaysWhenTheCurrentFolderHasTheConfig) {
    const TempProject project;

    CHECK(!projectDirectoryToUse(project.root, "config.json", project.root).has_value());
}

DROGON_TEST(ProjectDirectoryMovesFromTheBuildFolderToTheProject) {
    const TempProject project;

    const auto directory = projectDirectoryToUse(project.buildDirectory, "config.json", project.root);

    REQUIRE(directory.has_value());
    CHECK(*directory == project.root);
}

DROGON_TEST(ProjectDirectoryStaysWhenTheProjectHasNoConfig) {
    const TempProject project;
    std::filesystem::remove(project.root / "config.json");

    CHECK(!projectDirectoryToUse(project.buildDirectory, "config.json", project.root).has_value());
}
