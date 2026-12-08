# 0002. Three layers per feature

- Status: Accepted
- Date: 2026-12-08

## Context

Without structure, HTTP handling, business rules and SQL end up in the same controller. That code is hard to test
without a server and a database, and hard to change when the API or the storage changes.

## Decision

We will organize code by feature (`src/features/<feature>/`), each with three layers:

- `domain`: models, validators, use cases and repository interfaces. Pure C++; the only Drogon include allowed is
  `<drogon/utils/coroutine.h>` for `drogon::Task`.
- `data`: repository implementations (`Sqlite*Repository`) and mappers between ORM models and domain models.
- `api`: controllers and DTOs. Controllers parse the request, call one use case and map the result to JSON.

Code shared by features lives in `src/shared` (pure C++) and `src/api` (HTTP). `AppDependencies` builds repositories
and use cases; controllers receive only the use cases they need through their constructor.

## Consequences

- Use cases are tested with `*Spy` repositories, with no database or HTTP server; `Sqlite*` classes get integration
  tests against a real database.
- Storage or API changes stay in one layer.
- More files per feature than a single controller would need; a new feature follows the `trips` feature as a template.
