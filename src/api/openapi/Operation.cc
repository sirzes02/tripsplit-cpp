#include "api/openapi/Operation.h"

#include <cctype>
#include <regex>
#include <utility>

namespace tripsplit::api::openapi {

namespace {

std::string statusKey(drogon::HttpStatusCode status) {
    return std::to_string(static_cast<int>(status));
}

Json::Value ref(const std::string& section, const std::string& name) {
    Json::Value json;
    json["$ref"] = "#/components/" + section + "/" + name;

    return json;
}

// "participantId" -> "Id of the participant"
std::string describePathParameter(const std::string& name) {
    const std::string entity = name.ends_with("Id") ? name.substr(0, name.size() - 2) : name;
    std::string words;

    for (const char letter : entity) {
        if (std::isupper(static_cast<unsigned char>(letter)) != 0) {
            words += ' ';
            words += static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        } else {
            words += letter;
        }
    }

    return name.ends_with("Id") ? "Id of the " + words : words;
}

Json::Value pathParameter(const std::string& name) {
    Json::Value parameter;
    parameter["name"] = name;
    parameter["in"] = "path";
    parameter["required"] = true;
    parameter["description"] = describePathParameter(name);
    parameter["schema"]["type"] = "string";

    return parameter;
}

} // namespace

Operation::Operation(drogon::HttpMethod method, const std::string& id, std::string path, const std::string& summary)
    : method_(method), path_(std::move(path)) {
    json_["operationId"] = id;
    json_["summary"] = summary;
    json_["parameters"] = Json::Value(Json::arrayValue);
    json_["responses"] = Json::Value(Json::objectValue);

    static const std::regex kPathParameter(R"(\{([A-Za-z]+)\})");

    for (std::sregex_iterator match(path_.begin(), path_.end(), kPathParameter), end; match != end; ++match) {
        json_["parameters"].append(pathParameter((*match)[1].str()));
    }
}

Operation Operation::get(const std::string& id, const std::string& path, const std::string& summary) {
    return {drogon::Get, id, path, summary};
}

Operation Operation::post(const std::string& id, const std::string& path, const std::string& summary) {
    return {drogon::Post, id, path, summary};
}

Operation Operation::put(const std::string& id, const std::string& path, const std::string& summary) {
    return {drogon::Put, id, path, summary};
}

Operation Operation::del(const std::string& id, const std::string& path, const std::string& summary) {
    return {drogon::Delete, id, path, summary};
}

Operation& Operation::describe(const std::string& description) {
    json_["description"] = description;
    return *this;
}

Schema Operation::useSchema(const std::string& name, const Schema& schema) {
    schemas_.emplace_back(name, schema);
    return Schema::ref(name);
}

Operation& Operation::jsonBody(const Schema& schema) {
    json_["requestBody"]["required"] = true;
    json_["requestBody"]["content"]["application/json"]["schema"] = schema.json();
    return fails({drogon::k400BadRequest, drogon::k413RequestEntityTooLarge});
}

Operation& Operation::query(const std::string& name, const std::string& description, const Schema& schema,
                            Schema::Presence presence) {
    Json::Value parameter;
    parameter["name"] = name;
    parameter["in"] = "query";
    parameter["required"] = presence == Schema::Presence::Required;
    parameter["description"] = description;
    parameter["schema"] = schema.json();
    json_["parameters"].append(parameter);

    return fails({drogon::k400BadRequest});
}

Operation& Operation::returns(drogon::HttpStatusCode status, const std::string& description, const Schema& schema,
                              const std::string& mediaType) {
    Json::Value& response = json_["responses"][statusKey(status)];
    response["description"] = description;
    response["content"][mediaType]["schema"] = schema.json();
    return *this;
}

Operation& Operation::page(const std::string& itemsKey, const Schema& item, const std::string& description) {
    addParameter("limit");
    addParameter("cursor");
    fails({drogon::k400BadRequest});

    return returns(drogon::k200OK, description,
                   Schema::object("One page of the list")
                       .property(itemsKey, Schema::array(item, "The items of this page"))
                       .property("nextCursor", Schema::string("Pass it as cursor to get the next page; null on the "
                                                              "last page")
                                                   .nullable()));
}

Operation& Operation::returnsNothing(const std::string& description) {
    json_["responses"][statusKey(drogon::k204NoContent)]["description"] = description;
    return *this;
}

Operation& Operation::fails(std::initializer_list<drogon::HttpStatusCode> statuses) {
    for (const auto status : statuses) {
        json_["responses"][statusKey(status)] = ref("responses", statusKey(status));
    }

    return *this;
}

Operation& Operation::versioned() {
    versioned_ = true;
    return *this;
}

Operation& Operation::conditional() {
    addParameter("If-Match");
    return fails({drogon::k400BadRequest, drogon::k412PreconditionFailed});
}

Operation& Operation::idempotent() {
    idempotent_ = true;
    addParameter("Idempotency-Key");
    return fails({drogon::k400BadRequest, drogon::k409Conflict, drogon::k422UnprocessableEntity});
}

void Operation::addParameter(const std::string& componentName) {
    json_["parameters"].append(ref("parameters", componentName));
}

Json::Value Operation::json() const {
    Json::Value json = json_;
    json["responses"]["500"] = ref("responses", "500");

    // Responses written here (not components/responses, which have their own headers)
    for (const auto& status : json["responses"].getMemberNames()) {
        Json::Value& response = json["responses"][status];

        if (response.isMember("$ref")) {
            continue;
        }

        Json::Value& headers = response["headers"];
        headers["X-Request-Id"] = ref("headers", "X-Request-Id");

        if (status.starts_with('2') && versioned_) {
            headers["ETag"] = ref("headers", "ETag");
        }
        if (status.starts_with('2') && idempotent_) {
            headers["Idempotent-Replayed"] = ref("headers", "Idempotent-Replayed");
        }
    }

    if (json["parameters"].empty()) {
        json.removeMember("parameters");
    }

    return json;
}

} // namespace tripsplit::api::openapi
