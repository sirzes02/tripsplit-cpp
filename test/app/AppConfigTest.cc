#include "app/AppConfig.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "shared/db/SqlitePragmas.h"

namespace {

using tripsplit::app::AppConfig;
using tripsplit::app::EnvironmentLookup;
using tripsplit::app::systemEnvironment;
using tripsplit::shared::sqliteConnectionPragmas;

// A temporary config file, deleted when the test ends.
struct TempConfigFile {
    std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("tripsplit-config-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");

    explicit TempConfigFile(const std::string& content) { std::ofstream(path) << content; }
    ~TempConfigFile() { std::filesystem::remove(path); }

    TempConfigFile(const TempConfigFile&) = delete;
    TempConfigFile& operator=(const TempConfigFile&) = delete;
    TempConfigFile(TempConfigFile&&) = delete;
    TempConfigFile& operator=(TempConfigFile&&) = delete;
};

constexpr Json::ArrayIndex kFirst = 0;

// The parts of config.json that AppConfig reads or overrides.
Json::Value makeFileConfig() {
    Json::Value config;
    config["listeners"][kFirst]["address"] = "0.0.0.0";
    config["listeners"][kFirst]["port"] = 5555;
    config["db_clients"][kFirst]["filename"] = "data/tripsplit.db";
    config["app"]["number_of_threads"] = 1;
    config["app"]["log"]["log_level"] = "DEBUG";

    return config;
}

EnvironmentLookup makeEnvironment(std::map<std::string, std::string> variables) {
    return [variables = std::move(variables)](const std::string& name) -> std::optional<std::string> {
        const auto variable = variables.find(name);

        if (variable == variables.end()) {
            return std::nullopt;
        }

        return variable->second;
    };
}

} // namespace

// fromJson

DROGON_TEST(AppConfigKeepsFileValuesWithoutVariables) {
    const auto config = AppConfig::fromJson(makeFileConfig(), makeEnvironment({}));

    auto expected = makeFileConfig();
    expected["db_clients"][kFirst]["initialization_queries"] =
        config.drogonConfig()["db_clients"][kFirst]["initialization_queries"];
    CHECK(config.drogonConfig() == expected);
    CHECK(config.databasePath() == "data/tripsplit.db");
}

DROGON_TEST(AppConfigAddsSqlitePragmasToTheDatabaseClient) {
    const auto config = AppConfig::fromJson(makeFileConfig(), makeEnvironment({}));
    const auto& queries = config.drogonConfig()["db_clients"][kFirst]["initialization_queries"];

    REQUIRE(queries.isArray());
    REQUIRE(queries.size() == sqliteConnectionPragmas().size());
    for (Json::ArrayIndex index = 0; index < queries.size(); ++index) {
        CHECK(queries[index].asString() == sqliteConnectionPragmas()[index]);
    }
}

DROGON_TEST(AppConfigOverridesValuesFromVariables) {
    const auto environment = makeEnvironment({{"TRIPSPLIT_PORT", "8080"},
                                              {"TRIPSPLIT_DB_PATH", "/var/lib/tripsplit/app.db"},
                                              {"TRIPSPLIT_LOG_LEVEL", "WARN"},
                                              {"TRIPSPLIT_THREADS", "0"}});
    const auto config = AppConfig::fromJson(makeFileConfig(), environment);
    const auto& json = config.drogonConfig();

    CHECK(json["listeners"][kFirst]["port"].asInt() == 8080);
    CHECK(config.databasePath() == "/var/lib/tripsplit/app.db");
    CHECK(json["app"]["log"]["log_level"].asString() == "WARN");
    CHECK(json["app"]["number_of_threads"].asInt() == 0);
}

DROGON_TEST(AppConfigTreatsEmptyVariablesAsUnset) {
    const auto environment = makeEnvironment({{"TRIPSPLIT_PORT", ""}});
    const auto config = AppConfig::fromJson(makeFileConfig(), environment);

    CHECK(config.drogonConfig()["listeners"][kFirst]["port"].asInt() == 5555);
}

DROGON_TEST(AppConfigRejectsInvalidPort) {
    for (const std::string port : {"abc", "0", "65536", "80a"}) {
        const auto environment = makeEnvironment({{"TRIPSPLIT_PORT", port}});
        CHECK_THROWS_AS((void)AppConfig::fromJson(makeFileConfig(), environment), std::runtime_error);
    }
}

DROGON_TEST(AppConfigRejectsInvalidLogLevel) {
    const auto environment = makeEnvironment({{"TRIPSPLIT_LOG_LEVEL", "VERBOSE"}});

    CHECK_THROWS_AS((void)AppConfig::fromJson(makeFileConfig(), environment), std::runtime_error);
}

DROGON_TEST(AppConfigRejectsNegativeThreads) {
    const auto environment = makeEnvironment({{"TRIPSPLIT_THREADS", "-1"}});

    CHECK_THROWS_AS((void)AppConfig::fromJson(makeFileConfig(), environment), std::runtime_error);
}

DROGON_TEST(AppConfigRequiresDatabasePath) {
    auto fileConfig = makeFileConfig();
    fileConfig.removeMember("db_clients");

    CHECK_THROWS_AS((void)AppConfig::fromJson(fileConfig, makeEnvironment({})), std::runtime_error);
}

// load

DROGON_TEST(AppConfigLoadReadsFileAndAppliesVariables) {
    const TempConfigFile file(R"({
        // Comments are allowed, like in Drogon's own config files
        "listeners": [{ "address": "0.0.0.0", "port": 5555 }],
        "db_clients": [{ "name": "default", "rdbms": "sqlite3", "filename": "data/tripsplit.db" }]
    })");
    const auto environment = makeEnvironment({{"TRIPSPLIT_PORT", "8080"}});

    const auto config = AppConfig::load(file.path, environment);

    CHECK(config.databasePath() == "data/tripsplit.db");
    CHECK(config.drogonConfig()["listeners"][kFirst]["port"].asInt() == 8080);
}

DROGON_TEST(AppConfigLoadRejectsMissingFile) {
    const auto missingPath = std::filesystem::temp_directory_path() / "tripsplit-config-does-not-exist.json";

    CHECK_THROWS_AS((void)AppConfig::load(missingPath, makeEnvironment({})), std::runtime_error);
}

DROGON_TEST(AppConfigLoadRejectsInvalidJson) {
    const TempConfigFile file(R"({ "listeners": [ )");

    CHECK_THROWS_AS((void)AppConfig::load(file.path, makeEnvironment({})), std::runtime_error);
}

// systemEnvironment

DROGON_TEST(SystemEnvironmentReadsProcessVariables) {
    constexpr auto kName = "TRIPSPLIT_TEST_ONLY_VARIABLE";

    ::setenv(kName, "value", 1);
    const auto value = systemEnvironment(kName);
    ::unsetenv(kName);

    REQUIRE(value.has_value());
    CHECK(*value == "value");
    CHECK(!systemEnvironment(kName).has_value());
}
