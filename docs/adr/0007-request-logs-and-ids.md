# 0007. JSON access logs and X-Request-Id

- Status: Accepted
- Date: 2026-12-08

## Context

When a user reports a problem, we need to find their request in the server logs and see what happened: status,
duration and any error. Free-text log lines are hard to filter, and nothing tied a response the app received to the
log lines it produced.

## Decision

We will:

- Give every request an id. If the client sends a valid `X-Request-Id` (up to 128 letters, digits, `.`, `_`, `:` or
  `-`), it is kept; otherwise the server generates a UUID. Every response returns it in `X-Request-Id`.
- Write one JSON line per request at `INFO` level: `time`, `requestId`, `method`, `path` (without the query string),
  `status` and `durationMs`.
- Include the request id in the log line of unexpected errors (500).

It is all done in `src/api/logging/RequestLogging.cc`, through Drogon's pre-sending advice; controllers do not log
requests themselves.

## Consequences

- Logs can be filtered with standard tools (`jq`) or loaded into a log service without parsing rules.
- The iOS app can send its own id and show it in error reports, which leads straight to the server log.
- Query strings are not logged, so values in them are not stored in the logs. Bodies are never logged.
- At `WARN` or above there are no access lines.
