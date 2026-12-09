# 0010. Unique values enforced by the database, reported as 409

- Status: Accepted
- Date: 2026-12-08

## Context

A participant's email must be unique within its trip. Checking first ("is the email taken?") and inserting afterwards leaves a gap: two
requests with the same email can both pass the check and both insert. The client also needs to tell this case apart
from a validation error, to show a message like "that email is already registered".

## Decision

We will enforce unique values with a `UNIQUE` constraint in the migration, never with a lookup before writing.

- Values are normalized by the domain validator before they are stored (the email trimmed and in lowercase), and the
  column uses `COLLATE NOCASE` as a second guard.
- The `Sqlite*Repository` catches the database error of the write, and when it is the constraint of that column
  (SQLite's message `UNIQUE constraint failed: <table>.<column>`, listing every column of a multi-column
  constraint) throws `shared::ConflictError`.
- `api::handleException` maps `ConflictError` to 409 with the code `conflict` (ADR 0004).

## Consequences

- No race between concurrent requests: the database decides, in the same statement as the write.
- Detection depends on the text of SQLite's message. It lives in one constant per repository and an integration test
  covers it, so a change in SQLite shows up as a failing test, not as a 500 in production.
- Every new unique column needs its constant, its mapping in the repository and a test that writes a duplicate.
