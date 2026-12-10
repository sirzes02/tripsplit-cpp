#include "shared/json/JsonText.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <json/reader.h>
#include <json/writer.h>

namespace tripsplit::shared {

std::string toCompactJson(const Json::Value& json) {
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";

    return Json::writeString(writer, json);
}

namespace {

// jsoncpp's own indented output puts the { of a member on its own line; this writes the usual layout instead
// ("key": {), which reads and diffs better
void writePretty(const Json::Value& json, const std::string& indent, std::string& out) {
    static const std::string kStep = "  ";
    const bool isObject = json.isObject();

    if ((!isObject && !json.isArray()) || json.empty()) {
        Json::StreamWriterBuilder scalar;
        scalar["indentation"] = "";
        scalar["emitUTF8"] = true;
        out += Json::writeString(scalar, json);
        return;
    }

    out += isObject ? "{\n" : "[\n";
    const auto names = isObject ? json.getMemberNames() : std::vector<std::string>{};

    for (Json::ArrayIndex index = 0; index < json.size(); ++index) {
        out += indent + kStep;

        if (isObject) {
            out += toCompactJson(Json::Value(names[index])) + ": ";
            writePretty(json[names[index]], indent + kStep, out);
        } else {
            writePretty(json[index], indent + kStep, out);
        }

        out += index + 1 < json.size() ? ",\n" : "\n";
    }

    out += indent + (isObject ? "}" : "]");
}

} // namespace

std::string toPrettyJson(const Json::Value& json) {
    std::string out;
    writePretty(json, "", out);

    return out + "\n";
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
