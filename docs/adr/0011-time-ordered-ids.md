# 0011. Time-ordered ids (UUIDv7)

- Status: Accepted
- Date: 2026-12-08

## Context

Lists are ordered by `created_at DESC, id DESC` (ADR 0006). Timestamps are stored in whole seconds, so rows created in
the same second are ordered only by their id. Ids were random UUIDs (version 4), which made the order inside one
second total but arbitrary: "newest first" did not hold for rows created close together.

Options considered: storing timestamps in milliseconds (changes the stored and JSON format of every timestamp, the
clock, the cursor and needs a migration that rewrites existing rows), documenting the limitation, or making the ids
themselves follow creation order.

## Decision

We will create entity ids as UUID version 7 (RFC 9562): the first 48 bits are the Unix time in milliseconds and a
12-bit counter keeps ids from the same millisecond in order, so a later id compares greater, also as lowercase text.

- Repositories get ids from `shared::IdGenerator` (`UuidV7Generator` in `AppDependencies`), never from
  `drogon::utils::getUuid()`.
- The generator reads the real clock, not `shared::Clock`: it needs milliseconds, and an id has no business meaning a
  test would fix. Tests that need known ids insert rows directly.
- Request ids (`X-Request-Id`, ADR 0007) stay random: they are never sorted.

## Consequences

- Rows created in the same second come out newest first, with no change to timestamps, cursors or the JSON format.
- Ids reveal when the entity was created, to the millisecond. That is already visible in `createdAt`.
- Rows created before this change keep their version 4 ids; only their order inside a shared second stays arbitrary.
- A new entity type takes an `IdGenerator` in its `Sqlite*Repository` constructor.
