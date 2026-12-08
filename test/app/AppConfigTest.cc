#include "app/AppConfig.h"

#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include <drogon/drogon_test.h>
#include <json/value.h>

namespace {

using tripsplit::app::AppConfig;
using tripsplit::app::EnvironmentLookup;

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

    CHECK(config.drogonConfig() == makeFileConfig());
    CHECK(config.databasePath() == "data/tripsplit.db");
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
