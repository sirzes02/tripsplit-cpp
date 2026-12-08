#include "api/RequestBody.h"

#include "shared/errors/ValidationError.h"

namespace tripsplit::api {

const Json::Value& requireJsonBody(const drogon::HttpRequestPtr& request) {
    const auto& json = request->getJsonObject();

    if (!json) {
        throw shared::ValidationError("body must be valid JSON");
    }

    return *json;
}

} // namespace tripsplit::api
