# 0014. The OpenAPI document is generated from the code

- Status: Accepted
- Date: 2026-12-10

## Context

Clients (the iOS app, and later others) need a machine-readable description of the API: to generate their models,
to browse the endpoints and to see in a pull request what a change does to the API. A hand-written `openapi.yaml`
falls behind the code as soon as someone forgets to update it, and the README's endpoint table already had to be kept
in sync by hand.

Drogon has no OpenAPI generator and C++ has no reflection, so nothing can read the routes and DTO fields on its own.
The options were: write the document by hand and validate the Hurl traffic against it in CI (it still has to be
edited by hand), infer it from the Hurl traffic (automatic, but it cannot know which fields are optional, their
limits or the possible errors), or build it from descriptions kept in the code, next to what they describe.

## Decision

We will build the OpenAPI 3.1 document in the server from three sources, with `api::openapi` (`src/api/openapi/`):

- Each controller has a static `documentation()` next to its `METHOD_LIST`: one `Operation` per route, with its
  summary, body, query parameters, responses, errors and headers. Path parameters come from the path.
- Each DTO has `kSchemaName`, `schema()` (what `toJson` writes) and, when it reads a body, `inputSchema()` (what
  `fromJson` reads), with the limits taken from the validators' constants. An operation names its DTOs by type
  (`body<TripDto>()`, `returns<TripDto>(...)`), which brings their schemas into the document: there is no list of DTOs.
- Controllers are registered only through `app::ApiControllers::add<Controller>(...)`, which also takes their
  `documentation()`: there is no list of controllers to forget either. The C++20 concepts `DocumentedController`,
  `DocumentedDto` and `DocumentedInputDto` turn a missing function into a compile error.
- The shared pieces (Error body, error responses, pagination, `If-Match`, `Idempotency-Key`, `ETag`, `X-Request-Id`)
  are defined once in `OpenApiDocument.cc`.

We will not use a base class for controllers or DTOs: these functions are static, which a virtual function cannot
require, and controllers already derive from `drogon::HttpController`.

Nothing is allowed to drift:

- At startup the server compares the routes Drogon registered with the documented operations, and refuses to start
  when a route has no operation, an operation has no route, two schemas share a name or a `$ref` points to nothing.
- Each DTO test checks that `toJson` writes exactly the fields of `schema()`, and that `inputSchema()` marks as
  required exactly the fields `fromJson` rejects a body without.
- The server publishes the document at `GET /openapi.json` and a Scalar page at `GET /docs`. `docs/openapi.json` is a
  copy written by `./scripts/openapi.sh`, never edited by hand, and a ctest test (`api/openapi_up_to_date`) fails when
  it differs from what the server generates.

## Consequences

- A new route or field needs its description in the same change, or the server does not start or a test fails; the
  message says what is missing.
- Descriptions are written in C++, which is wordier than YAML, but they live next to the code they describe.
- `docs/openapi.json` shows every API change in the pull request diff, and clients can generate code from it.
- What the schemas cannot express (shares adding up to 10000, `endDate` on or after `startDate`) is said in their
  descriptions and enforced by the validators, as before.
- The README no longer lists the endpoints: `/docs` and `docs/openapi.json` do.
- `/docs` loads Scalar from a CDN at its major version; the server itself gains no dependency.
