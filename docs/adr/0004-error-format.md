# 0004. One error format, translated in one place

- Status: Accepted
- Date: 2026-12-08

## Context

The iOS app has to show useful messages and react to specific errors. If each controller builds errors its own way,
and Drogon's own errors (unknown route, wrong method, body too large) come back as HTML, the client cannot handle them
consistently. Database messages must never reach clients.

## Decision

We will return every error with the same JSON body:

```json
{ "error": { "code": "validation_error", "message": "endDate must be on or after startDate" } }
```

- The domain throws typed errors (`ValidationError`, `NotFoundError`, subclasses of `shared::DomainError` with a
  `code()`). It knows nothing about HTTP.
- `api::handleException` is the only place that maps them to status codes (400, 404). Anything else is a 500
  `internal_error`; its details are only logged.
- `api::registerErrorResponses` converts the errors Drogon generates itself (404, 405, 413, ...) to the same body.
- Bodies are built with `makeErrorResponse`.

## Consequences

- Clients switch on `code`, a stable string, and show `message`.
- Controllers contain no error handling for expected cases; they let typed errors propagate.
- A new error kind means a new `DomainError` subclass and one line in `handleException`.
