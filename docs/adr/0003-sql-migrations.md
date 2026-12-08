# 0003. Plain SQL migrations applied on startup

- Status: Accepted
- Date: 2026-12-08

## Context

The schema will change as features are added. Every copy of the database (developers, CI, tests, production) has to
reach the same schema, in order, without manual steps. Generic migration tools add a runtime (Node, Python, Java) to a
C++ project.

## Decision

We will keep migrations as numbered SQL files in `db/migrations/NNNN_description.sql`, applied by our own
`SqliteMigrator` (SQLite C API) when the server starts, before it accepts requests.

- Applied versions are recorded in a `schema_migrations` table.
- Each file runs in its own transaction: it is applied completely or not at all.
- If a migration fails, the server logs the error and does not start.
- The tests apply the same migrations to a temporary database.

## Consequences

- No extra tools; the schema is reviewable SQL.
- A migration that has been applied is never edited: changes go in a new file.
- There are no "down" migrations; undoing a change is another forward migration.
- The migrator is SQLite-specific and would need a port if the database changes ([0001](0001-drogon-cpp20-sqlite.md)).
