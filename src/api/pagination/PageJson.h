#pragma once

#include <string>

#include <json/value.h>

#include "api/pagination/CursorCodec.h"
#include "shared/pagination/Page.h"

namespace tripsplit::api {

// The response body of any list endpoint: { "<itemsKey>": [...], "nextCursor": "..." | null }
struct PageJson {
    // itemToJson converts one item, usually the feature's DTO: [](const Trip& trip) { return TripDto::toJson(trip); }
    template <typename T, typename ItemToJson>
    [[nodiscard]] static Json::Value toJson(const shared::Page<T>& page, const std::string& itemsKey,
                                            ItemToJson itemToJson) {
        Json::Value items(Json::arrayValue); // [] rather than null when the page is empty

        for (const auto& item : page.items) {
            items.append(itemToJson(item));
        }

        Json::Value json;
        json[itemsKey] = items;
        json["nextCursor"] = page.nextCursor ? Json::Value(CursorCodec::encode(*page.nextCursor)) : Json::Value();

        return json;
    }
};

} // namespace tripsplit::api
