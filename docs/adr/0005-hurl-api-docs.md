# 0005. Hurl files as API documentation and tests

- Status: Accepted
- Date: 2026-12-08

## Context

Developers working on the iOS app need to know how to call each endpoint: method, URL, body, responses and errors.
Swagger/OpenAPI is the usual answer, but Drogon cannot generate a spec from the code, and a hand-written spec drifts
from the server without anyone noticing.

## Decision

We will document the API with [Hurl](https://hurl.dev) files in `hurl/<feature>/`: plain-text HTTP requests with
their expected responses (`crud.hurl` for the happy path, `errors.hurl` for errors). The README explains the
conventions shared by all endpoints.

The same files run as tests: CI starts the server and runs every Hurl file against it, and the coverage report
includes them.

## Consequences

- The documentation cannot drift: if it is wrong, CI fails.
- Every new or changed route updates its Hurl files in the same change.
- No interactive "try it" page or generated client code as OpenAPI tools offer. If that becomes necessary, an OpenAPI
  spec can be added and checked against these same requests.
