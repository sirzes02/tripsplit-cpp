#include "shared/db/SqliteMigrator.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <drogon/drogon_test.h>

namespace {

using tripsplit::shared::SqliteMigrator;

// A temporary folder with a database path and a migrations directory, deleted when the test ends.
struct TempWorkspace {
    std::filesystem::path root =
        std::filesystem::temp_directory_path() /
        ("tripsplit-migrator-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::path databasePath = root / "data" / "test.db";
    std::filesystem::path migrationsDirectory = root / "migrations";

    TempWorkspace() { std::filesystem::create_directories(migrationsDirectory); }
    ~TempWorkspace() { std::filesystem::remove_all(root); }

    TempWorkspace(const TempWorkspace&) = delete;
    TempWorkspace& operator=(const TempWorkspace&) = delete;
    TempWorkspace(TempWorkspace&&) = delete;
    TempWorkspace& operator=(TempWorkspace&&) = delete;

    void addFile(const std::string& fileName, const std::string& content) const {
        std::ofstream(migrationsDirectory / fileName) << content;
    }

    [[nodiscard]] SqliteMigrator migrator() const { return {databasePath, migrationsDirectory}; }
};

} // namespace

// migrate

DROGON_TEST(MigratorAppliesPendingMigrationsInFilenameOrder) {
    const TempWorkspace workspace;
    workspace.addFile("0002_add_index.sql", "CREATE INDEX items_name ON items (name);");
    workspace.addFile("0001_create_tables.sql", "CREATE TABLE items (name TEXT); CREATE TABLE tags (name TEXT);");

    const std::vector<std::string> expected{"0001_create_tables", "0002_add_index"};
    CHECK(workspace.migrator().migrate() == expected);
}

DROGON_TEST(MigratorSkipsMigrationsAlreadyApplied) {
    const TempWorkspace workspace;
    workspace.addFile("0001_create_items.sql", "CREATE TABLE items (name TEXT);");
    (void)workspace.migrator().migrate();

    CHECK(workspace.migrator().migrate().empty());

    workspace.addFile("0002_create_tags.sql", "CREATE TABLE tags (name TEXT);");
    const std::vector<std::string> expected{"0002_create_tags"};
    CHECK(workspace.migrator().migrate() == expected);
}

DROGON_TEST(MigratorRollsBackFailedMigration) {
    const TempWorkspace workspace;
    workspace.addFile("0001_create_items.sql", "CREATE TABLE items (name TEXT); THIS IS NOT SQL;");

    CHECK_THROWS(workspace.migrator().migrate());

    // If the rollback had failed, items would already exist and this would throw "table items already exists"
    workspace.addFile("0001_create_items.sql", "CREATE TABLE items (name TEXT);");
    const std::vector<std::string> expected{"0001_create_items"};
    CHECK(workspace.migrator().migrate() == expected);
}

DROGON_TEST(MigratorRejectsForeignKeyViolations) {
    const TempWorkspace workspace;
    // Foreign keys are off while migrations run, so the orphan row is inserted; the check afterwards must catch it
    workspace.addFile("0001_create_tables.sql", "CREATE TABLE parents (id TEXT PRIMARY KEY);"
                                                "CREATE TABLE children (parent_id TEXT REFERENCES parents (id));"
                                                "INSERT INTO children (parent_id) VALUES ('missing');");

    CHECK_THROWS(workspace.migrator().migrate());
}

DROGON_TEST(MigratorIgnoresFilesThatAreNotSql) {
    const TempWorkspace workspace;
    workspace.addFile("README.md", "not a migration");

    CHECK(workspace.migrator().migrate().empty());
}
