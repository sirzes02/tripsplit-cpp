#pragma once

#include <string>
#include <vector>

namespace tripsplit::shared {

// Settings SQLite keeps per connection, not in the database file, so every connection has to run them (the server's
// and the tests' DB clients get them as initialization queries):
//   foreign_keys = ON     enforce REFERENCES constraints; SQLite ignores them by default
//   busy_timeout = 5000   wait up to 5 s for a lock instead of failing at once with "database is locked"
//   synchronous = NORMAL  safe with WAL and faster than FULL; a power cut can lose the last commits, never corrupt
// journal_mode = WAL is stored in the file, so SqliteMigrator sets it once.
[[nodiscard]] inline std::vector<std::string> sqliteConnectionPragmas() {
    return {
        "PRAGMA foreign_keys = ON",
        "PRAGMA busy_timeout = 5000",
        "PRAGMA synchronous = NORMAL",
    };
}

} // namespace tripsplit::shared
