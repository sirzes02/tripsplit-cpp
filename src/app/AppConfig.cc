#include "app/AppConfig.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <json/reader.h>

#include "shared/db/SqlitePragmas.h"

namespace tripsplit::app {

namespace {

// Json::Value::operator[](0) is ambiguous (int vs const char*), so array indexes use this constant.
constexpr Json::ArrayIndex kFirst = 0;

constexpr std::array<std::string_view, 6> kLogLevels{"TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL"};

std::optional<std::string> readVariable(const EnvironmentLookup& environment, const std::string& name) {
    auto value = environment(name);

    if (!value || value->empty()) {
        return std::nullopt; // an empty variable counts as unset
    }

    return value;
}

int parseInteger(const std::string& name, const std::string& text, int min, int max) {
    int value = 0;
    const char* end = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, value);

    if (error != std::errc{} || ptr != end || value < min || value > max) {
        throw std::runtime_error(name + " must be an integer between " + std::to_string(min) + " and " +
                                 std::to_string(max) + ", got \"" + text + "\"");
    }

    return value;
}

Json::Value readJsonFile(const std::filesystem::path& path) {
    std::ifstream file(path);

    if (!file) {
        throw std::runtime_error("cannot read " + path.string());
    }

    const Json::CharReaderBuilder builder;
    Json::Value root;
    std::string errors;

    if (!Json::parseFromStream(builder, file, &root, &errors)) {
        throw std::runtime_error("invalid " + path.string() + ": " + errors);
    }

    return root;
}

} // namespace

std::optional<std::string> systemEnvironment(const std::string& name) {
    const char* value = std::getenv(name.c_str());

    if (value == nullptr) {
        return std::nullopt;
    }

    return std::string(value);
}

AppConfig AppConfig::load(const std::filesystem::path& configPath, const EnvironmentLookup& environment) {
    return fromJson(readJsonFile(configPath), environment);
}

AppConfig AppConfig::fromJson(Json::Value fileConfig, const EnvironmentLookup& environment) {
    if (const auto port = readVariable(environment, "TRIPSPLIT_PORT")) {
        fileConfig["listeners"][kFirst]["port"] = parseInteger("TRIPSPLIT_PORT", *port, 1, 65535);
    }

    if (const auto databasePath = readVariable(environment, "TRIPSPLIT_DB_PATH")) {
        fileConfig["db_clients"][kFirst]["filename"] = *databasePath;
    }

    if (const auto logLevel = readVariable(environment, "TRIPSPLIT_LOG_LEVEL")) {
        if (std::ranges::find(kLogLevels, *logLevel) == kLogLevels.end()) {
            throw std::runtime_error(
                "TRIPSPLIT_LOG_LEVEL must be one of TRACE, DEBUG, INFO, WARN, ERROR, FATAL, got \"" + *logLevel + "\"");
        }

        fileConfig["app"]["log"]["log_level"] = *logLevel;
    }

    if (const auto threads = readVariable(environment, "TRIPSPLIT_THREADS")) {
        fileConfig["app"]["number_of_threads"] = parseInteger("TRIPSPLIT_THREADS", *threads, 0, 256);
    }

    // Always added in code, not in config.json: the app relies on them (foreign keys, lock waits)
    auto& initializationQueries = fileConfig["db_clients"][kFirst]["initialization_queries"];
    for (const auto& pragma : shared::sqliteConnectionPragmas()) {
        initializationQueries.append(pragma);
    }

    AppConfig config(std::move(fileConfig));

    if (config.databasePath().empty()) {
        throw std::runtime_error("db_clients[0].filename is not set (config.json or TRIPSPLIT_DB_PATH)");
    }

    return config;
}

std::string AppConfig::databasePath() const {
    return drogonConfig_["db_clients"][kFirst]["filename"].asString();
}

AppConfig::AppConfig(Json::Value drogonConfig) : drogonConfig_(std::move(drogonConfig)) {}

} // namespace tripsplit::app
