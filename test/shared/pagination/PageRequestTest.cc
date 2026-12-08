#include "shared/pagination/PageRequest.h"

#include <cstddef>

#include <drogon/drogon_test.h>

#include "shared/errors/ValidationError.h"

namespace {

using tripsplit::shared::PageRequest;
using tripsplit::shared::ValidationError;

PageRequest withLimit(int limit) {
    return PageRequest{.limit = limit, .after = std::nullopt};
}

} // namespace

// resolvedLimit

DROGON_TEST(PageRequestUsesDefaultLimitWhenNotSent) {
    CHECK(PageRequest{}.resolvedLimit() == std::size_t{PageRequest::kDefaultLimit});
}

DROGON_TEST(PageRequestAcceptsLimitsAtTheBounds) {
    CHECK(withLimit(1).resolvedLimit() == std::size_t{1});
    CHECK(withLimit(PageRequest::kMaxLimit).resolvedLimit() == std::size_t{PageRequest::kMaxLimit});
}

DROGON_TEST(PageRequestRejectsLimitsOutOfRange) {
    CHECK_THROWS_AS((void)withLimit(0).resolvedLimit(), ValidationError);
    CHECK_THROWS_AS((void)withLimit(-1).resolvedLimit(), ValidationError);
    CHECK_THROWS_AS((void)withLimit(PageRequest::kMaxLimit + 1).resolvedLimit(), ValidationError);
}
