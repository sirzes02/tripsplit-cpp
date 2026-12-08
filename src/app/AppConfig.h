#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <string>

#include <json/value.h>

namespace tripsplit::app {

// Returns the value of an environment variable, or std::nullopt if it is not set.
using EnvironmentLookup = std::function<std::optional<std::string>(const std::string&)>;

[[nodiscard]] std::optional<std::string> systemEnvironment(const std::string& name);

// Server configuration: config.json provides the defaults and TRIPSPLIT_* environment variables override them.
//   TRIPSPLIT_PORT       listeners[0].port
//   TRIPSPLIT_DB_PATH    db_clients[0].filename
//   TRIPSPLIT_LOG_LEVEL  app.log.log_level (TRACE, DEBUG, INFO, WARN, ERROR, FATAL)
//   TRIPSPLIT_THREADS    app.number_of_threads (0 = one per CPU core)
class AppConfig {
public:
    // Both throw std::runtime_error when the file cannot be read or a value is invalid.
    [[nodiscard]] static AppConfig load(const std::filesystem::path& configPath,
                                        const EnvironmentLookup& environment = systemEnvironment);
    [[nodiscard]] static AppConfig fromJson(Json::Value fileConfig, const EnvironmentLookup& environment);

    // The final configuration, ready for drogon::app().loadConfigJson(...).
    [[nodiscard]] const Json::Value& drogonConfig() const { return drogonConfig_; }
    [[nodiscard]] std::string databasePath() const;

private:
    explicit AppConfig(Json::Value drogonConfig);

    Json::Value drogonConfig_;
};

} // namespace tripsplit::app
