#include "shared/idempotency/SqliteIdempotencyStore.h"

#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <drogon/HttpAppFramework.h>
#include <json/reader.h>
#include <json/value.h>
#include <json/writer.h>

#include "shared/time/DateFormat.h"

namespace tripsplit::shared {

namespace {

std::string headersToJson(const std::map<std::string, std::string>& headers) {
    Json::Value json(Json::objectValue);
    for (const auto& [name, value] : headers) {
        json[name] = value;
    }

    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    return Json::writeString(writer, json);
}

std::map<std::string, std::string> headersFromJson(const std::string& text) {
    Json::Value json;
    std::string errors;
    const Json::CharReaderBuilder builder;
    const std::unique_ptr<Json::CharReader> reader(builder.newCharReader());

    std::map<std::string, std::string> headers;
    if (!reader->parse(text.data(), text.data() + text.size(), &json, &errors) || !json.isObject()) {
        return headers;
    }

    for (const auto& name : json.getMemberNames()) {
        headers[name] = json[name].asString();
    }

    return headers;
}

} // namespace

SqliteIdempotencyStore::SqliteIdempotencyStore(std::shared_ptr<const Clock> clock, std::chrono::seconds retention,
                                               std::string dbClientName)
    : clock_(std::move(clock)), retention_(retention), dbClientName_(std::move(dbClientName)) {}

drogon::Task<bool> SqliteIdempotencyStore::reserve(std::string key, std::string fingerprint) {
    const auto now = clock_->now();
    const auto client = dbClient();

    co_await client->execSqlCoro("DELETE FROM idempotency_keys WHERE created_at < ?",
                                 formatTimestamp(now - retention_));

    // The primary key makes this atomic: of two requests with the same key, only one inserts the row
    const auto result = co_await client->execSqlCoro(
        "INSERT INTO idempotency_keys (idempotency_key, fingerprint, created_at) VALUES (?, ?, ?) "
        "ON CONFLICT (idempotency_key) DO NOTHING",
        key, fingerprint, formatTimestamp(now));

    co_return result.affectedRows() == 1;
}

drogon::Task<std::optional<IdempotencyRecord>> SqliteIdempotencyStore::find(std::string key) {
    const auto result = co_await dbClient()->execSqlCoro(
        "SELECT fingerprint, status, content_type, body, headers FROM idempotency_keys WHERE idempotency_key = ?", key);

    if (result.empty()) {
        co_return std::nullopt;
    }

    const auto row = result.front();
    IdempotencyRecord record{.fingerprint = row["fingerprint"].as<std::string>(), .response = std::nullopt};

    if (!row["status"].isNull()) {
        record.response = StoredResponse{
            .status = row["status"].as<int>(),
            .contentType = row["content_type"].as<std::string>(),
            .body = row["body"].as<std::string>(),
            .headers = headersFromJson(row["headers"].as<std::string>()),
        };
    }

    co_return record;
}

drogon::Task<> SqliteIdempotencyStore::complete(std::string key, StoredResponse response) {
    co_await dbClient()->execSqlCoro(
        "UPDATE idempotency_keys SET status = ?, content_type = ?, body = ?, headers = ? WHERE idempotency_key = ?",
        response.status, response.contentType, response.body, headersToJson(response.headers), key);
}

drogon::Task<> SqliteIdempotencyStore::release(std::string key) {
    co_await dbClient()->execSqlCoro("DELETE FROM idempotency_keys WHERE idempotency_key = ?", key);
}

// Resolved on each call: Drogon creates its DB clients inside app().run(), after the store is built.
drogon::orm::DbClientPtr SqliteIdempotencyStore::dbClient() const {
    return drogon::app().getDbClient(dbClientName_);
}

} // namespace tripsplit::shared
