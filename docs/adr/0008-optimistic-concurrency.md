# 0008. Optimistic concurrency with versions, ETag and If-Match

- Status: Accepted
- Date: 2026-12-08

## Context

Several people edit the same trip from their phones. With plain `PUT`, two clients that loaded the same trip both
save, and the second silently overwrites the first one's changes ("lost update"). Locking a trip while someone edits
it does not work for mobile clients that go offline.

## Decision

We will use optimistic concurrency, the standard HTTP way:

- Each trip has a `version` column: 1 when created, +1 on every update. It is returned in the body (`version`) and as
  the `ETag` header (`"3"`) of single-trip responses. `updated_at` records when it last changed.
- `PUT` and `DELETE` accept `If-Match: "<version>"`. The repository checks and writes in one SQL statement
  (`... WHERE id = ? AND version = ?`), so two clients cannot both write from the same version. If the version is
  different, the server answers `412 version_conflict` and changes nothing.
- `If-Match` is optional: without it (or with `*`), the write happens as before ("last write wins"), so existing
  clients keep working. A malformed `If-Match` is a `400`.
- The version is a counter rather than `updated_at`, because timestamps have one-second precision and two updates in
  the same second would get the same tag.

## Consequences

- The iOS app should keep the ETag (or `version`) of the trip it shows, send it in `If-Match`, and on 412 reload the
  trip and let the user reapply the change.
- Every new editable resource follows the same pattern: `version` + `updated_at` columns, `api::ETag` in the
  controller, `expectedVersion` through the use case to the repository.
- `If-None-Match` / `304 Not Modified` for reads is not implemented yet; the same ETag would support it.
