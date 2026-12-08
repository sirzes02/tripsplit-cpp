#include "api/pagination/PageJson.h"

#include <chrono>
#include <string>

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "api/pagination/CursorCodec.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace {

using tripsplit::api::CursorCodec;
using tripsplit::api::PageJson;
using tripsplit::shared::Cursor;
using tripsplit::shared::Page;

// Items are plain strings here: PageJson works with any type and any item converter.
Json::Value itemToJson(const std::string& item) {
    Json::Value json;
    json["name"] = item;

    return json;
}

Cursor makeCursor() {
    return Cursor{.createdAt = std::chrono::sys_days{std::chrono::year{2026} / 12 / 8}, .id = "item-2"};
}

} // namespace

// toJson

DROGON_TEST(PageJsonWritesItemsUnderTheGivenKey) {
    const Page<std::string> page{.items = {"first", "second"}, .nextCursor = std::nullopt};

    const auto json = PageJson::toJson(page, "things", itemToJson);

    REQUIRE(json["things"].isArray());
    CHECK(json["things"].size() == 2);
    CHECK(json["things"][Json::ArrayIndex{1}]["name"].asString() == "second");
}

DROGON_TEST(PageJsonWritesNextCursorAsOpaqueString) {
    const Page<std::string> page{.items = {"first"}, .nextCursor = makeCursor()};

    const auto json = PageJson::toJson(page, "things", itemToJson);

    REQUIRE(json["nextCursor"].isString());
    CHECK(CursorCodec::decode(json["nextCursor"].asString()) == makeCursor());
}

DROGON_TEST(PageJsonWritesNullNextCursorOnLastPage) {
    const Page<std::string> page{.items = {"first"}, .nextCursor = std::nullopt};

    const auto json = PageJson::toJson(page, "things", itemToJson);

    CHECK(json.isMember("nextCursor"));
    CHECK(json["nextCursor"].isNull());
}

DROGON_TEST(PageJsonWritesEmptyPageAsArray) {
    const auto json = PageJson::toJson(Page<std::string>{}, "things", itemToJson);

    // An empty array, not null: clients can always iterate the items
    CHECK(json["things"].isArray());
    CHECK(json["things"].empty());
}
