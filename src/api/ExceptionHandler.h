#pragma once

#include <exception>
#include <functional>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

namespace tripsplit::api {

// Single place that turns exceptions into HTTP error responses.
void handleException(const std::exception& exception, const drogon::HttpRequestPtr& request,
                     const std::function<void(const drogon::HttpResponsePtr&)>& callback);

} // namespace tripsplit::api
