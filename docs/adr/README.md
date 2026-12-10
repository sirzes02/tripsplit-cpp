# Architecture decision records

Each file records one decision that shapes the project: the problem, what was decided, and what it costs. They
explain *why* the code is the way it is, which the code itself cannot say.

| ADR                                        | Decision                                          | Status   |
| ------------------------------------------ | ------------------------------------------------- | -------- |
| [0001](0001-drogon-cpp20-sqlite.md)        | Drogon, C++20 and SQLite                          | Accepted |
| [0002](0002-feature-layers.md)             | Three layers per feature                          | Accepted |
| [0003](0003-sql-migrations.md)             | Plain SQL migrations applied on startup           | Accepted |
| [0004](0004-error-format.md)               | One error format, translated in one place         | Accepted |
| [0005](0005-hurl-api-docs.md)              | Hurl files as API documentation and tests         | Accepted |
| [0006](0006-cursor-pagination.md)          | Keyset (cursor) pagination for lists              | Accepted |
| [0007](0007-request-logs-and-ids.md)       | JSON access logs and X-Request-Id                 | Accepted |
| [0008](0008-optimistic-concurrency.md)     | Optimistic concurrency: version, ETag, If-Match   | Accepted |
| [0009](0009-idempotency-keys.md)           | Idempotency-Key for safe retries of POST          | Accepted |
| [0010](0010-unique-constraints.md)         | Unique values enforced by the database, as 409    | Accepted |
| [0011](0011-time-ordered-ids.md)           | Time-ordered ids (UUIDv7)                         | Accepted |
| [0012](0012-money-and-expense-shares.md)   | Money in integer cents, splits in basis points    | Accepted |
| [0013](0013-settlements-as-recorded-payments.md) | Settlements are recorded payments           | Accepted |
| [0014](0014-openapi-generated-from-the-code.md)  | The OpenAPI document is generated from code | Accepted |

## Adding a decision

1. Copy [`template.md`](template.md) to `NNNN-short-title.md` with the next number.
2. Fill it in: keep it short (one screen) and write it when the decision is made, in the same change.
3. Add it to the table above.

ADRs are not edited to change a decision. Write a new one, set the old one's status to
`Superseded by [NNNN](NNNN-....md)` and update the table.
