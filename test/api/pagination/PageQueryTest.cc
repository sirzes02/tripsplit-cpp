#include "api/pagination/PageQuery.h"

#include <chrono>
#include <string>

#include <drogon/HttpRequest.h>
#include <drogon/drogon_test.h>

#include "api/pagination/CursorCodec.h"
#include "shared/errors/ValidationError.h"
#include "shared/pagination/Cursor.h"

namespace {

using tripsplit::api::CursorCodec;
using tripsplit::api::PageQuery;
using tripsplit::shared::Cursor;
using tripsplit::shared::ValidationError;

// A GET request with the given query parameters; an empty value leaves the parameter out.
drogon::HttpRequestPtr makeRequest(const std::string& limit, const std::string& cursor) {
    auto request = drogon::HttpRequest::newHttpRequest();

    if (!limit.empty()) {
        request->setParameter("limit", limit);
    }

    if (!cursor.empty()) {
        request->setParameter("cursor", cursor);
    }

    return request;
}

Cursor makeCursor() {
    return Cursor{.createdAt = std::chrono::sys_days{std::chrono::year{2026} / 12 / 8}, .id = "trip-2"};
}

} // namespace

// fromRequest

DROGON_TEST(PageQueryWithoutParametersAsksForFirstPage) {
    const auto request = PageQuery::fromRequest(makeRequest("", ""));

    CHECK(!request.limit.has_value());
    CHECK(!request.after.has_value());
}

DROGON_TEST(PageQueryReadsLimitAndCursor) {
    const auto request = PageQuery::fromRequest(makeRequest("5", CursorCodec::encode(makeCursor())));

    CHECK(request.limit == 5);
    CHECK(request.after == makeCursor());
}

DROGON_TEST(PageQueryLeavesLimitRangeToPageRequest) {
    // -1 is an integer: PageRequest::resolvedLimit() is the one that rejects it
    CHECK(PageQuery::fromRequest(makeRequest("-1", "")).limit == -1);
}

DROGON_TEST(PageQueryRejectsLimitThatIsNotAnInteger) {
    CHECK_THROWS_AS((void)PageQuery::fromRequest(makeRequest("abc", "")), ValidationError);
    CHECK_THROWS_AS((void)PageQuery::fromRequest(makeRequest("1.5", "")), ValidationError);
    CHECK_THROWS_AS((void)PageQuery::fromRequest(makeRequest("10abc", "")), ValidationError);
    CHECK_THROWS_AS((void)PageQuery::fromRequest(makeRequest("99999999999", "")), ValidationError);
}

DROGON_TEST(PageQueryRejectsInvalidCursor) {
    CHECK_THROWS_AS((void)PageQuery::fromRequest(makeRequest("", "not-a-cursor")), ValidationError);
}
