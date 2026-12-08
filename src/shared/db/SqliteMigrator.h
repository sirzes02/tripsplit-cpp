#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace tripsplit::shared {

// Applies the pending .sql files of a directory to a SQLite database, in filename order.
// Each migration runs in its own transaction and is recorded in the schema_migrations table.
// Also switches the database to WAL mode, and fails if the migrations leave foreign key violations.
class SqliteMigrator {
public:
    SqliteMigrator(std::filesystem::path databasePath, std::filesystem::path migrationsDirectory);

    // Returns the versions applied by this call (empty if the database was up to date). Throws on failure.
    std::vector<std::string> migrate() const;

private:
    std::filesystem::path databasePath_;
    std::filesystem::path migrationsDirectory_;
};

} // namespace tripsplit::shared
