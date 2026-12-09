#include "shared/db/SqliteMigrator.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <trantor/utils/Logger.h>

#include <sqlite3.h>

namespace tripsplit::shared {

namespace {

struct DatabaseCloser {
    void operator()(sqlite3* database) const noexcept { sqlite3_close(database); }
};

struct StatementFinalizer {
    void operator()(sqlite3_stmt* statement) const noexcept { sqlite3_finalize(statement); }
};

using DatabaseHandle = std::unique_ptr<sqlite3, DatabaseCloser>;
using StatementHandle = std::unique_ptr<sqlite3_stmt, StatementFinalizer>;

constexpr auto kCreateMigrationsTable = R"sql(
    CREATE TABLE IF NOT EXISTS schema_migrations (
        version    TEXT PRIMARY KEY NOT NULL,
        applied_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ', 'now'))
    )
)sql";

using RowCallback = int (*)(void*, int, char**, char**);

// Runs one or more SQL statements; sqlite3_exec handles files with several statements.
void execute(sqlite3* database, const std::string& sql, RowCallback onRow = nullptr, void* context = nullptr) {
    char* rawError = nullptr;

    if (sqlite3_exec(database, sql.c_str(), onRow, context, &rawError) != SQLITE_OK) {
        const std::string message = rawError != nullptr ? rawError : sqlite3_errmsg(database);
        sqlite3_free(rawError);
        throw std::runtime_error(message);
    }
}

DatabaseHandle openDatabase(const std::filesystem::path& databasePath) {
    // SQLite creates the file but not its folder (data/ is not committed)
    if (databasePath.has_parent_path()) {
        std::filesystem::create_directories(databasePath.parent_path());
    }

    sqlite3* rawDatabase = nullptr;
    const int result = sqlite3_open(databasePath.string().c_str(), &rawDatabase);
    DatabaseHandle database(rawDatabase); // sqlite3_open may allocate a handle even when it fails

    if (result != SQLITE_OK) {
        throw std::runtime_error("cannot open " + databasePath.string() + ": " + sqlite3_errmsg(rawDatabase));
    }

    return database;
}

int collectVersion(void* context, int /*columnCount*/, char** values, char** /*columnNames*/) {
    static_cast<std::set<std::string>*>(context)->insert(values[0]);
    return 0;
}

std::set<std::string> appliedVersions(sqlite3* database) {
    std::set<std::string> versions;
    execute(database, "SELECT version FROM schema_migrations", collectVersion, &versions);

    return versions;
}

void recordVersion(sqlite3* database, const std::string& version) {
    sqlite3_stmt* rawStatement = nullptr;

    if (sqlite3_prepare_v2(database, "INSERT INTO schema_migrations (version) VALUES (?)", -1, &rawStatement,
                           nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(database));
    }

    const StatementHandle statement(rawStatement);
    sqlite3_bind_text(statement.get(), 1, version.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(statement.get()) != SQLITE_DONE) {
        throw std::runtime_error(sqlite3_errmsg(database));
    }
}

int countRow(void* context, int /*columnCount*/, char** /*values*/, char** /*columnNames*/) {
    ++*static_cast<int*>(context);
    return 0;
}

bool hasForeignKeyViolations(sqlite3* database) {
    int violations = 0;
    execute(database, "PRAGMA foreign_key_check", countRow, &violations);

    return violations > 0;
}

std::vector<std::filesystem::path> migrationFiles(const std::filesystem::path& directory) {
    std::vector<std::filesystem::path> files;

    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == ".sql") {
            files.push_back(entry.path());
        }
    }

    std::ranges::sort(files);
    return files;
}

std::string readFile(const std::filesystem::path& path) {
    const std::ifstream file(path);

    if (!file) {
        throw std::runtime_error("cannot read " + path.string());
    }

    std::ostringstream content;
    content << file.rdbuf();

    return content.str();
}

void applyMigration(sqlite3* database, const std::string& version, const std::string& sql) {
    execute(database, "BEGIN");

    try {
        execute(database, sql);
        recordVersion(database, version);
        execute(database, "COMMIT");
    } catch (const std::exception& error) {
        sqlite3_exec(database, "ROLLBACK", nullptr, nullptr, nullptr); // best effort: the original error matters
        throw std::runtime_error(version + ": " + error.what());
    }
}

} // namespace

SqliteMigrator::SqliteMigrator(std::filesystem::path databasePath, std::filesystem::path migrationsDirectory)
    : databasePath_(std::move(databasePath)), migrationsDirectory_(std::move(migrationsDirectory)) {}

std::vector<std::string> SqliteMigrator::migrate() const {
    const DatabaseHandle database = openDatabase(databasePath_);
    // Stored in the file: every later connection (the server's) uses WAL, so reads do not block the writer
    execute(database.get(), "PRAGMA journal_mode = WAL");
    execute(database.get(), kCreateMigrationsTable);

    const auto applied = appliedVersions(database.get());
    std::vector<std::string> newlyApplied;

    for (const auto& file : migrationFiles(migrationsDirectory_)) {
        auto version = file.stem().string(); // "0001_create_trips"

        if (applied.contains(version)) {
            continue;
        }

        applyMigration(database.get(), version, readFile(file));
        LOG_INFO << "Applied migration " << version;
        newlyApplied.push_back(std::move(version));
    }

    // Migrations run with foreign keys off (SQLite's default), which table rebuilds need; check the result instead
    if (hasForeignKeyViolations(database.get())) {
        throw std::runtime_error("migrations left rows that break foreign keys (see PRAGMA foreign_key_check)");
    }

    return newlyApplied;
}

} // namespace tripsplit::shared
