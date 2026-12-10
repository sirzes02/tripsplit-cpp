#include "api/openapi/OpenApiDocument.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>

#include <drogon/utils/Utilities.h>

#include "api/idempotency/IdempotentRequests.h"
#include "shared/pagination/PageRequest.h"

namespace tripsplit::api::openapi {

namespace {

std::string methodName(drogon::HttpMethod method) {
    return std::string(drogon::to_string_view(method));
}

std::string lowercase(std::string text) {
    std::ranges::transform(text, text.begin(), [](unsigned char letter) { return std::tolower(letter); });
    return text;
}

std::string describe(drogon::HttpMethod method, const std::string& path) {
    return methodName(method) + " " + path;
}

Json::Value errorSchema() {
    return Schema::object("The body of every error response")
        .property("error",
                  Schema::object("What went wrong")
                      .property("code", Schema::string("Stable code to tell errors apart in code")
                                            .oneOf({"validation_error", "bad_request", "not_found", "conflict",
                                                    "version_conflict", "idempotency_key_reused", "request_in_progress",
                                                    "method_not_allowed", "payload_too_large", "internal_error"}))
                      .property("message", Schema::string("Explanation for a person; may change between versions")))
        .json();
}

Json::Value headerRef(const std::string& name) {
    Json::Value json;
    json["$ref"] = "#/components/headers/" + name;

    return json;
}

Json::Value errorResponse(const std::string& description) {
    Json::Value response;
    response["description"] = description;
    response["content"]["application/json"]["schema"]["$ref"] = "#/components/schemas/Error";
    response["headers"]["X-Request-Id"] = headerRef("X-Request-Id");

    return response;
}

Json::Value errorResponses() {
    Json::Value responses;
    responses["400"] = errorResponse("The body, a query parameter or a header is not valid (validation_error), or the "
                                     "body is not JSON (bad_request)");
    responses["404"] = errorResponse("The resource does not exist, or belongs to another trip (not_found)");
    responses["409"] = errorResponse("The request conflicts with other data, such as removing a participant that "
                                     "expenses use (conflict), or a request with the same Idempotency-Key is still "
                                     "running (request_in_progress)");
    responses["412"] = errorResponse("If-Match does not match the current version: someone else changed it. Get it "
                                     "again and retry (version_conflict)");
    responses["413"] = errorResponse("The request body is too large (payload_too_large)");
    responses["422"] = errorResponse("The Idempotency-Key was used before with another request "
                                     "(idempotency_key_reused)");
    responses["500"] = errorResponse("Something went wrong on the server (internal_error)");

    return responses;
}

Json::Value parameter(const std::string& name, const std::string& in, const std::string& description,
                      const Schema& schema) {
    Json::Value json;
    json["name"] = name;
    json["in"] = in;
    json["required"] = false;
    json["description"] = description;
    json["schema"] = schema.json();

    return json;
}

Json::Value parameters() {
    Json::Value json;
    json["limit"] = parameter("limit", "query",
                              "How many items to return, " + std::to_string(shared::PageRequest::kDefaultLimit) +
                                  " when it is not sent",
                              Schema::integer("").minimum(1).maximum(shared::PageRequest::kMaxLimit));
    json["cursor"] =
        parameter("cursor", "query", "The nextCursor of the previous page, to get the next one", Schema::string(""));
    json["If-Match"] = parameter("If-Match", "header",
                                 "The ETag of the version you read. The change fails with 412 if someone changed "
                                 "it since; without the header it always applies",
                                 Schema::string("").example("\"3\""));
    json[kIdempotencyKeyHeader] = parameter(kIdempotencyKeyHeader, "header",
                                            "A key you choose, such as a UUID. Retrying with the same key and body "
                                            "returns the first response instead of creating it again",
                                            Schema::string("").pattern("^[A-Za-z0-9_-]{1,255}$"));

    return json;
}

Json::Value header(const std::string& description, const Schema& schema) {
    Json::Value json;
    json["description"] = description;
    json["schema"] = schema.json();

    return json;
}

Json::Value headers() {
    Json::Value json;
    json["X-Request-Id"] = header("The id of the request in the server logs: the one sent by the client if it is "
                                  "valid, otherwise a new one",
                                  Schema::string(""));
    json["ETag"] = header("The version of the resource, to send back in If-Match", Schema::string("").example("\"3\""));
    json[kIdempotentReplayedHeader] =
        header("true when this is the saved response of an earlier request with the same Idempotency-Key",
               Schema::string("").oneOf({"true"}));

    return json;
}

// Every "$ref" value in json
void collectReferences(const Json::Value& json, std::set<std::string>& references) {
    if (json.isObject()) {
        for (const auto& name : json.getMemberNames()) {
            if (name == "$ref") {
                references.insert(json[name].asString());
            } else {
                collectReferences(json[name], references);
            }
        }
    } else if (json.isArray()) {
        for (const auto& item : json) {
            collectReferences(item, references);
        }
    }
}

} // namespace

Json::Value buildDocument(const ApiDescription& api) {
    Json::Value document;
    document["openapi"] = "3.1.0";
    document["info"]["title"] = api.title;
    document["info"]["version"] = api.version;
    document["info"]["description"] = api.description;
    document["tags"] = Json::Value(Json::arrayValue);
    document["paths"] = Json::Value(Json::objectValue);

    for (const auto& tag : api.tags) {
        Json::Value tagJson;
        tagJson["name"] = tag.name;
        tagJson["description"] = tag.description;
        document["tags"].append(tagJson);

        for (const auto& operation : tag.operations) {
            Json::Value operationJson = operation.json();
            operationJson["tags"].append(tag.name);
            document["paths"][operation.path()][lowercase(methodName(operation.method()))] = operationJson;
        }
    }

    document["components"]["schemas"]["Error"] = errorSchema();

    for (const auto& tag : api.tags) {
        for (const auto& operation : tag.operations) {
            for (const auto& [name, schema] : operation.schemas()) {
                document["components"]["schemas"][name] = schema.json();
            }
        }
    }

    document["components"]["responses"] = errorResponses();
    document["components"]["parameters"] = parameters();
    document["components"]["headers"] = headers();

    return document;
}

std::vector<std::string> findMismatches(const std::vector<Route>& routes, const std::vector<Tag>& tags) {
    std::vector<std::string> mismatches;
    std::set<std::string> routed;
    std::set<std::string> documented;
    std::set<std::string> operationIds;
    std::map<std::string, Json::Value> schemas{{"Error", errorSchema()}};

    for (const auto& route : routes) {
        routed.insert(describe(route.method, route.path));
    }

    for (const auto& tag : tags) {
        for (const auto& operation : tag.operations) {
            const auto name = describe(operation.method(), operation.path());
            const auto id = operation.json()["operationId"].asString();

            if (!documented.insert(name).second) {
                mismatches.push_back(name + " is documented twice");
            }
            if (!operationIds.insert(id).second) {
                mismatches.push_back("operationId " + id + " is used twice");
            }
            if (!routed.contains(name)) {
                mismatches.push_back(name + " is documented but has no route: fix its Operation in " + tag.name);
            }
            for (const auto& [schemaName, schema] : operation.schemas()) {
                const auto [known, added] = schemas.try_emplace(schemaName, schema.json());
                if (!added && known->second != schema.json()) {
                    mismatches.push_back("two different schemas are named " + schemaName + ": rename one kSchemaName");
                }
            }
        }
    }

    for (const auto& name : routed) {
        if (!documented.contains(name)) {
            mismatches.push_back(name + " has no OpenAPI operation: add it to its controller's documentation()");
        }
    }

    return mismatches;
}

std::vector<std::string> unresolvedReferences(const Json::Value& document) {
    static const std::string kPrefix = "#/components/";
    std::set<std::string> references;
    collectReferences(document, references);

    std::vector<std::string> unresolved;
    for (const auto& reference : references) {
        const auto slash = reference.find('/', kPrefix.size());
        const auto section = reference.substr(kPrefix.size(), slash - kPrefix.size());
        const auto name = slash == std::string::npos ? "" : reference.substr(slash + 1);

        if (!reference.starts_with(kPrefix) || !document["components"][section].isMember(name)) {
            unresolved.push_back(reference.starts_with(kPrefix) ? reference.substr(kPrefix.size()) : reference);
        }
    }

    return unresolved;
}

} // namespace tripsplit::api::openapi
