#pragma once

#include <drogon/HttpRequest.h>

#include "shared/pagination/PageRequest.h"

namespace tripsplit::api {

// Reads the pagination query parameters of any list endpoint: ?limit=N&cursor=...
struct PageQuery {
    // Throws shared::ValidationError when limit is not an integer or cursor was not issued by this API.
    // The range of limit is checked later, by PageRequest::resolvedLimit().
    [[nodiscard]] static shared::PageRequest fromRequest(const drogon::HttpRequestPtr& request);
};

} // namespace tripsplit::api
