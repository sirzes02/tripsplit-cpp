#pragma once

#include <drogon/HttpRequest.h>
#include <json/value.h>

namespace tripsplit::api {

// The request body parsed as JSON. Throws shared::ValidationError when it is missing or not valid JSON.
// The reference lives as long as the request.
[[nodiscard]] const Json::Value& requireJsonBody(const drogon::HttpRequestPtr& request);

} // namespace tripsplit::api
