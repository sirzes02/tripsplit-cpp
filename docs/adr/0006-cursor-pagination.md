# 0006. Keyset (cursor) pagination for lists

- Status: Accepted
- Date: 2026-12-08

## Context

List endpoints cannot return every row. With `offset`/`page` pagination, a row inserted while the client is paging
shifts the pages, so the app shows duplicates or skips rows, and large offsets get slower because the database still
reads the skipped rows.

## Decision

We will paginate lists with keyset pagination and an opaque cursor:

- Order by a timestamp plus the id (`created_at DESC, id DESC`), so the order is total even when timestamps repeat,
  and back that order with an index.
- `GET ...?limit=20&cursor=...` returns `{ "<items>": [...], "nextCursor": "..." | null }`. `limit` is 1–100
  (default 20).
- The cursor is the base64url of the last row's sort key. Clients must treat it as opaque.
- The repository fetches `limit + 1` rows to know whether there is a next page.
- The shared pieces (`shared::PageRequest`, `shared::Page<T>`, `api::PageQuery`, `api::PageJson`) are reused by
  every list; features do not write their own.

## Consequences

- Pages are stable while data changes, and every page costs the same.
- No "jump to page N" and no total count; the app scrolls forward, which fits an infinite list.
- Changing the sort order or the cursor contents breaks cursors that clients already hold.
