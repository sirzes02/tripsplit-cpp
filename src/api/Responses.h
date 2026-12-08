#pragma once

#include <cstdint>

#include <drogon/HttpResponse.h>
#include <json/value.h>

namespace tripsplit::api {

// A single editable resource: its JSON body plus its ETag (docs/adr/0008), so the client can send it back in If-Match.
[[nodiscard]] drogon::HttpResponsePtr makeVersionedResponse(const Json::Value& body, std::int64_t version,
                                                            drogon::HttpStatusCode status = drogon::k200OK);

// An empty 204 response, for writes that return nothing (DELETE).
[[nodiscard]] drogon::HttpResponsePtr makeNoContentResponse();

} // namespace tripsplit::api
