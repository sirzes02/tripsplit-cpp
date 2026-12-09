#include "features/trips/domain/usecases/ListTripsUseCase.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <stdexcept>

#include <drogon/drogon_test.h>
#include <drogon/utils/coroutine.h>

#include "mocks/TripRepositorySpy.h"
#include "shared/errors/ValidationError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/PageRequest.h"
#include "support/TripTestData.h"

namespace {

using tripsplit::shared::Cursor;
using tripsplit::shared::PageRequest;
using tripsplit::shared::ValidationError;
using tripsplit::trips::ListTripsUseCase;
using tripsplit::trips::TripRepositorySpy;
using tripsplit::trips::testdata::makeTrip;

// SUT Factory

struct Sut {
    std::shared_ptr<TripRepositorySpy> repository;
    ListTripsUseCase useCase;
};

Sut makeSut() {
    auto repository = std::make_shared<TripRepositorySpy>();
    return Sut{.repository = repository, .useCase = ListTripsUseCase(repository)};
}

Cursor makeCursor() {
    return Cursor{.createdAt = std::chrono::sys_seconds{std::chrono::seconds{1'800'000'000}}, .id = "trip-9"};
}

} // namespace

// execute

DROGON_TEST(ListTripsReturnsRepositoryPage) {
    auto sut = makeSut();
    sut.repository->stubbedPage.items = {makeTrip("trip-1"), makeTrip("trip-2")};
    sut.repository->stubbedPage.nextCursor = makeCursor();

    const auto page = drogon::sync_wait(sut.useCase.execute(PageRequest{}));

    REQUIRE(page.items.size() == 2);
    CHECK(page.items[0].id == "trip-1");
    CHECK(page.items[1].id == "trip-2");
    CHECK(page.nextCursor == makeCursor());
    CHECK(sut.repository->findPageCallCount == 1);
}

DROGON_TEST(ListTripsUsesDefaultLimitWhenNotSent) {
    auto sut = makeSut();

    (void)drogon::sync_wait(sut.useCase.execute(PageRequest{}));

    CHECK(sut.repository->lastPageLimit == std::size_t{PageRequest::kDefaultLimit});
    CHECK(!sut.repository->lastPageAfter.has_value());
}

DROGON_TEST(ListTripsPassesLimitAndCursorToRepository) {
    auto sut = makeSut();
    const PageRequest request{.limit = 5, .after = makeCursor()};

    (void)drogon::sync_wait(sut.useCase.execute(request));

    CHECK(sut.repository->lastPageLimit == std::size_t{5});
    CHECK(sut.repository->lastPageAfter == makeCursor());
}

DROGON_TEST(ListTripsRejectsLimitOutOfRangeWithoutQueryingRepository) {
    auto sut = makeSut();
    const PageRequest request{.limit = 0, .after = std::nullopt};

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(request)), ValidationError);
    CHECK(sut.repository->findPageCallCount == 0);
}

DROGON_TEST(ListTripsPropagatesRepositoryErrors) {
    auto sut = makeSut();
    sut.repository->errorToThrow = std::runtime_error("database is down");

    CHECK_THROWS_AS(drogon::sync_wait(sut.useCase.execute(PageRequest{})), std::runtime_error);
}
