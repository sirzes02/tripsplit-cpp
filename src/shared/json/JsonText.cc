#include "shared/json/JsonText.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include <json/reader.h>
#include <json/writer.h>

namespace tripsplit::shared {

std::string toCompactJson(const Json::Value& json) {
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";

    return Json::writeString(writer, json);
}

std::optional<Json::Value> parseJson(std::string_view text) {
    const Json::CharReaderBuilder builder;
    const std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
    Json::Value json;
    std::string errors;

    if (!reader->parse(text.data(), text.data() + text.size(), &json, &errors)) {
        return std::nullopt;
    }

    return json;
}

} // namespace tripsplit::shared
