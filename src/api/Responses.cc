#include "api/Responses.h"

#include <cstdint>

#include "api/concurrency/ETag.h"

namespace tripsplit::api {

drogon::HttpResponsePtr makeVersionedResponse(const Json::Value& body, std::int64_t version,
                                              drogon::HttpStatusCode status) {
    auto response = drogon::HttpResponse::newHttpJsonResponse(body);
    response->setStatusCode(status);
    ETag::set(response, version);

    return response;
}

drogon::HttpResponsePtr makeNoContentResponse() {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setStatusCode(drogon::k204NoContent);

    return response;
}

} // namespace tripsplit::api
