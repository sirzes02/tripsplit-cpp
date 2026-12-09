#define DROGON_TEST_MAIN
#include <chrono>
#include <exception>
#include <filesystem>
#include <future>
#include <iostream>
#include <string>
#include <thread>

#include <drogon/drogon.h>
#include <drogon/drogon_test.h>
#include <drogon/orm/DbConfig.h>

#include "shared/db/SqliteMigrator.h"
#include "shared/db/SqlitePragmas.h"
#include "support/TestDatabase.h"

namespace {

int runTests(int argc, char** argv) {
    using namespace drogon;

    // Integration tests run against a real SQLite file with the real migrations. Drogon only accepts new DB clients
    // before app().run(), so it is created and registered here.
    const auto databasePath =
        std::filesystem::temp_directory_path() /
        ("tripsplit-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".db");
    tripsplit::shared::SqliteMigrator(databasePath, TRIPSPLIT_MIGRATIONS_DIR).migrate();
    app().addDbClient(orm::Sqlite3Config{
        .connectionNumber = 1,
        .filename = databasePath.string(),
        .name = tripsplit::testsupport::kTestDbClientName,
        .timeout = -1.0,
        .initializationQueries = tripsplit::shared::sqliteConnectionPragmas(),
    });

    std::promise<void> p1;
    std::future<void> f1 = p1.get_future();

    // Start the main loop on another thread
    std::thread thr([&]() {
        // Queues the promise to be fulfilled after starting the loop
        app().getLoop()->queueInLoop([&p1]() { p1.set_value(); });
        app().run();
    });

    // The future is only satisfied after the event loop started
    f1.get();
    const int status = test::run(argc, argv);

    // Ask the event loop to shutdown and wait
    app().getLoop()->queueInLoop([]() { app().quit(); });
    thr.join();

    // WAL mode adds two files next to the database
    for (const auto* suffix : {"", "-wal", "-shm"}) {
        std::filesystem::remove(databasePath.string() + suffix);
    }
    return status;
}

} // namespace

int main(int argc, char** argv) {
    // A failure while setting up the test database is reported instead of ending in std::terminate with no message
    try {
        return runTests(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "Tests could not start: " << error.what() << '\n';
    } catch (...) {
        std::cerr << "Tests could not start: unknown error\n";
    }

    return 1;
}
