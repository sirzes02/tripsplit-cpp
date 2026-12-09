#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/Criteria.h>
#include <drogon/orm/DbClient.h>
#include <drogon/utils/coroutine.h>

#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::shared {

// One page of a table in keyset order (docs/adr/0006-cursor-pagination.md): newest first by created_at, with the id
// breaking ties so the order is total. Starts right after `after` (or at the newest row) and sets nextCursor only
// when more rows follow.
//
// Model is a generated ORM class with created_at and id columns (back them with an index); toDomain converts one row
// into an item with `createdAt` and `id`, usually the feature's Mapper::toDomain. scope limits the rows to page
// through, such as the participants of one trip (put its columns first in the index); without it the whole table is
// paged.
template <typename Model, typename ToDomain>
drogon::Task<Page<std::invoke_result_t<ToDomain, const Model&>>>
findKeysetPage(drogon::orm::DbClientPtr client, std::size_t limit, std::optional<Cursor> after, ToDomain toDomain,
               std::optional<drogon::orm::Criteria> scope = std::nullopt) {
    using drogon::orm::CompareOperator;
    using drogon::orm::Criteria;
    using Item = std::invoke_result_t<ToDomain, const Model&>;

    drogon::orm::CoroMapper<Model> mapper(client);
    mapper.orderBy(Model::Cols::_created_at, drogon::orm::SortOrder::DESC);
    mapper.orderBy(Model::Cols::_id, drogon::orm::SortOrder::DESC);
    mapper.limit(limit + 1); // one extra row tells whether there is a next page

    std::vector<Model> models;

    if (after) {
        // The rows that come after the cursor in (created_at DESC, id DESC) order.
        // Timestamps are stored as "YYYY-MM-DDTHH:MM:SSZ", so comparing the text compares the instants.
        const std::string createdAt = formatTimestamp(after->createdAt);
        const Criteria afterCursor = Criteria(Model::Cols::_created_at, CompareOperator::LT, createdAt) ||
                                     (Criteria(Model::Cols::_created_at, CompareOperator::EQ, createdAt) &&
                                      Criteria(Model::Cols::_id, CompareOperator::LT, after->id));
        models = co_await mapper.findBy(scope ? *scope && afterCursor : afterCursor);
    } else if (scope) {
        models = co_await mapper.findBy(*scope);
    } else {
        models = co_await mapper.findAll();
    }

    const bool hasNextPage = models.size() > limit;

    if (hasNextPage) {
        models.erase(models.begin() + static_cast<std::ptrdiff_t>(limit), models.end());
    }

    Page<Item> page;
    page.items.reserve(models.size());
    std::ranges::transform(models, std::back_inserter(page.items), toDomain);

    if (hasNextPage) {
        page.nextCursor = Cursor{.createdAt = page.items.back().createdAt, .id = page.items.back().id};
    }

    co_return page;
}

} // namespace tripsplit::shared
