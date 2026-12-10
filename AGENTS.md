# TripSplit API — Guidelines for coding agents

## Change approval

- This is a practice project: the developer types the code. Propose code and commands; do not apply them unless explicitly asked.
- Before making changes, show the proposed result first: a diff, the full new file content, or the exact commands to run.
- Wait for a clear confirmation before applying edits, staging files, committing, or pushing.
- Read-only inspection (reading files, `git status`, reading build output) does not need approval.

## Architecture

- Design decisions are recorded in `docs/adr/` (read the index before changing a convention). A new decision that changes how the project is built gets a new ADR from `docs/adr/template.md` in the same change; never rewrite an accepted ADR, supersede it.

- C++20 + Drogon. SQLite through the Drogon ORM.
- Each feature has three layers: `domain` (pure C++; the only Drogon include allowed is `<drogon/utils/coroutine.h>` for `drogon::Task`), `data` (ORM, repository implementations) and `api` (controllers, DTOs). Domain logic that is neither validation nor a use case, such as `ExpenseSplitter`, goes in `domain/services/`.
- Controllers stay thin: parse the request, call a use case, map the result to a JSON response. No business logic or SQL in controllers.
- `AppDependencies` (`src/app/`) builds repositories and use cases. `main.cc` creates controllers from it and registers them with `app::ApiControllers::add<Controller>(...)`, never `drogon::app().registerController` directly (it also documents them, docs/adr/0014).
- Controllers use `drogon::HttpController<T, false>` and receive their feature's use cases through their constructor, grouped in a `<Feature>UseCases` struct (`domain/usecases/TripUseCases.h`) that holds them by value; never pass `AppDependencies` into a controller.
- Repositories stay behind domain interfaces.
- Use coroutines for async work (`drogon::Task<>`, `co_await`, `CoroMapper`). No new callback-style handlers and no synchronous DB calls on the event loop.
- Domain errors are typed (`NotFoundError`, `ValidationError`, ...) and are translated to HTTP status codes in one place: the `kStatusByCode` table in `src/api/ExceptionHandler.cc`. A new `DomainError` subclass gets its `code` added there (a code missing from the table is answered as a 500). Never leak database error messages to clients.
- Secrets come from environment variables, never from committed config.
- The server reads `config.json`, `db/migrations/` and `data/` relative to the folder it runs from. Non-Release builds get `TRIPSPLIT_PROJECT_DIR` and move there when the current folder has no `config.json` (`src/app/ProjectDirectory.h`); never make a Release build depend on the source tree.
- `config.json` holds development defaults; `AppConfig` (`src/app/`) overrides them with `TRIPSPLIT_*` environment variables and validates them. New runtime settings follow the same pattern and are listed in the README.

## C++ style

- Coroutines take parameters by value, never by reference (they may outlive the caller's objects). A function that only prepares arguments and returns another coroutine's `Task` is not a coroutine itself (no `co_await`): it may take `const&`, since nothing it receives is kept in the `Task`.
- Line endings are LF everywhere (`.gitattributes`); new binary file types get a `binary` rule there.
- `.editorconfig` defines encoding, line endings and indentation for non-C++ files (4 spaces, 2 in YAML).
- `.clang-format` is the source of truth: 4-space indentation, 120 columns. Code must compile without warnings with `TRIPSPLIT_WARNING_FLAGS` (`CMakeLists.txt`: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wnon-virtual-dtor -Wold-style-cast ...`). Fix warnings with explicit `static_cast`s and the right types; never silence them with pragmas or by removing flags.
- PascalCase for types, camelCase for functions and variables, a trailing `_` for private members, `kName` for constants.
- Use `Id` in identifiers (`tripId`, `participantId`), never `ID`.
- One primary class per file, named after the class (`TripsController.h` / `.cc`). Folders are lowercase.
- `#pragma once` in headers. No `using namespace` in headers.
- Code lives in `namespace tripsplit::<feature>`.
- No raw `new`/`delete`. Use `std::shared_ptr` only where Drogon or shared ownership requires it; otherwise use values or `std::unique_ptr`.
- Pass non-trivial parameters by `const&`. Leave unused parameters unnamed (`const HttpRequestPtr& /*req*/`).
- Use `std::optional` instead of sentinel values; add `[[nodiscard]]` to functions whose result must be used.
- Never read the time directly (`system_clock::now()`): take a `shared::Clock` (`SystemClock` in `AppDependencies`) so tests can fix it with `testsupport::FixedClock`. The exceptions are the access log (`src/api/logging/RequestLogging.cc`), which measures how long the request took against Drogon's `request->creationDate()`, and `shared::UuidV7Generator`, which needs milliseconds (docs/adr/0011).
- Money is never `double`: use `int64_t` cents (`amountCents`). Check amounts and currency codes with `shared::requireAmountCents` / `shared::requireCurrencyCode` (`src/shared/validation/Money.h`), never with copies in a feature validator.

## Testing

- Use the Drogon test framework (`DROGON_TEST`, `CHECK`, `REQUIRE`, `CO_REQUIRE`) in `test/`.
- Use cases are tested with `*Spy` repositories from `test/mocks/`, without a database or HTTP server. Spies record call counts and allow injecting errors. A CRUD repository spy derives from `testsupport::RepositorySpyBase<Entity, NewEntity>` (`test/mocks/RepositorySpyBase.h`): each method is one `record*` call, and the spy only implements `makeEntity`, `applyChanges` and, for rules such as unique values, `checkWrite`. Never copy the bookkeeping into a new spy.
- `Sqlite*` classes get integration tests against the test database from `test/test_main.cc` (DB client `testsupport::kTestDbClientName`, real migrations). Start each test with `clearTable(...)` from `test/support/TestDatabase.h`, and insert the rows a test needs with its helpers (`insertTrip`, `insertParticipant`) and `testsupport::kNow` (`test/support/FixedClock.h`); add new shared helpers there instead of copying them between tests.
- The Drogon test framework has no `CHECK_FALSE`: write `CHECK(!...)`.
- DTOs and shared helpers (dates, text) have plain unit tests. Coverage: `./scripts/coverage.sh`.
- Do not build or run tests unless explicitly asked; when finishing a change, list the relevant tests.
- Tests run in parallel processes (`ctest --parallel`): temporary files and folders get their names from `testsupport::uniqueTempPath` (`test/support/TempPath.h`), never from a clock alone.
- Do not modify unrelated files.
- `DROGON_TEST` cases must be at global scope, never inside a namespace (Drogon finds them by class name). Helpers go in an anonymous namespace above them.

## Project conventions

### Domain and data

- Repository interfaces are abstract classes (`TripRepository`) with a virtual destructor. Implementations are prefixed by their kind: `Sqlite*Repository`, `InMemory*Repository`.
- Mappers expose `toDomain(...)` first and `toModel(...)` second. DTOs expose `fromJson(...)` and `toJson(...)`.
- `models/` is generated: never edit it by hand; it is excluded from formatting. After a migration that changes a table, regenerate it with `./scripts/generate-models.sh` (applies the migrations to a temporary database and runs `drogon_ctl`); list new tables in `models/model.json` ("tables").
- New entities get their id from `shared::IdGenerator` (`UuidV7Generator`, time-ordered, docs/adr/0011), received through the `Sqlite*Repository` constructor; never `drogon::utils::getUuid()`.
- Look up single entities by primary key or `Criteria`; never load everything and filter in memory.
- Turn broken constraints into domain errors with `shared::isUniqueViolation` / `shared::isForeignKeyViolation` (`src/shared/db/SqliteErrors.h`), never by searching SQLite's message text in a repository.
- Writes to several tables go in one transaction (`co_await dbClient()->newTransactionCoro()`, `transaction->rollback()` in a `catch (...)` that rethrows). Inside it, every query goes through the transaction, never `dbClient()`: the pool has one connection (`config.json`), which the transaction holds, so a query on `dbClient()` waits forever. Helpers take a `DbClientPtr` so they work with both.
- Checking that the parent trip exists on a write: a single `INSERT` relies on its foreign key (catch `isForeignKeyViolation` → `NotFoundError("trip not found")`); a write inside a transaction checks explicitly first (`shared::requireTrip`).
- Resources nested under a trip use `src/shared/db/TripScope.h`: `shared::inTrip<Model>(tripId)` as the `ParentScope` of lookups, updates and deletes, `shared::tripExists` / `shared::requireTrip`, and `shared::requireParticipantsOfTrip` to check that the participants a row names belong to its trip. Never copy them into a repository.
- Schema changes go in a new `db/migrations/NNNN_description.sql`; the server applies pending migrations on startup (`SqliteMigrator`). Never edit a migration that has already been applied. Foreign keys are enforced (`shared/db/SqlitePragmas.h`): declare relations with `REFERENCES` and an explicit `ON DELETE`. New per-connection SQLite settings go in `sqliteConnectionPragmas()`, never only in `config.json`.

### Controllers

- Named `<Feature>Controller`, routes under `/api/v1/<feature>`. What belongs to a trip is nested under it: `/api/v1/trips/{tripId}/<feature>` and `/api/v1/trips/{tripId}/<feature>/{<entity>Id}`. The only exceptions are `HealthController` (`/health`, `/health/ready`) and `DocsController` (`/openapi.json`, `/docs`).
- Nested resources are always looked up within their trip (`WHERE id = ? AND trip_id = ?`): one from another trip is not found. Listing or creating under an unknown trip is `NotFoundError("trip not found")`; a single item of an unknown trip is `"<entity> not found"`, with no extra query to tell the cases apart (README, Conventions).
- A new external dependency the server needs (another database, a third-party API) gets its own check in the `health` feature and is reported by `/health/ready`.
- Error body: `{ "error": { "code": "...", "message": "..." } }`. Build it with `makeErrorResponse` (`src/api/ErrorResponses.h`); errors Drogon generates itself are converted there too.
- Every response gets an `X-Request-Id` and one JSON access log line (`src/api/logging/RequestLogging.cc`). Do not add per-request logging in controllers; when logging an error for a request, include `requestIdOf(request)`.
- List endpoints use keyset (cursor) pagination with the shared pieces, never feature copies: `api::PageQuery::fromRequest` → use case taking `shared::PageRequest` → repository `findPage(limit, after)` returning `shared::Page<T>` (built on `shared::findKeysetPage`, `src/shared/db/KeysetPage.h`) → `api::PageJson::toJson(page, "<items>", ...)`. Order by a timestamp plus the id so the order is total, and back it with an index.
- Editable resources use optimistic concurrency (docs/adr/0008): `version` and `updated_at` columns, `version` and `updatedAt` in the JSON, `api::makeVersionedResponse` (`src/api/Responses.h`, sets the ETag) on single-resource responses, and `api::ETag::expectedVersion(request)` passed as `expectedVersion` to the use case and repository, which check it in the same SQL statement as the write and throw `shared::VersionConflictError` (412). Repositories use the helpers in `src/shared/db/VersionedRows.h` (`findByPrimaryKeyOrNull`, `existsByPrimaryKey`, `throwIfVersionConflict`, `deleteVersioned`, `versionConflict`) instead of copies; nested resources pass a `shared::ParentScope` with their `trip_id` column (`Model::Cols::_trip_id`).
- `POST` routes that create something wrap their handler in `idempotentRequests_->handle(request, ...)` (`api::IdempotentRequests`, docs/adr/0009), received through the controller constructor.
- DTOs (`<Feature>Dto`) only convert request and response bodies; query parameters and pagination are not their job.
- Validators live in `domain/validators/`, not in `domain/models/`.
- Every route is documented and tested in `hurl/<feature>/` (happy path in `crud.hurl`, errors in `errors.hurl`). Add or update those requests in the same change as the route.
- OpenAPI is generated from the code (docs/adr/0014): every route has an `api::openapi::Operation` in its controller's static `documentation()` (next to `METHOD_LIST`; the server refuses to start otherwise), every DTO has `kSchemaName`, `schema()` and (if it reads a body) `inputSchema()` with limits from the validators' constants, checked by its DTO test with `testsupport::schemaProblems` / `inputSchemaProblems`. Operations name DTOs by type (`body<Dto>()`, `returns<Dto>(...)`, `returnsPage<Dto>(...)`), never by schema name; `Schema::ref` and inline schemas are only for bodies without a DTO. Extra query parameters use `Operation::query`. No base class for controllers or DTOs: the `DocumentedController` / `DocumentedDto` concepts check them. Never edit `docs/openapi.json`: run `./scripts/openapi.sh` (ctest's `api/openapi_up_to_date` fails until you do).

## Build workflow

- New clone: `./scripts/setup.sh` (Brewfile tools, clang-tidy, git hooks, build, tests). A new tool goes in the `Brewfile`, which CI installs too (`.github/actions/setup`); never `brew install` it only in a workflow.
- Presets in `CMakePresets.json` (`dev`, `sanitize`, `coverage`, `release`), each in `build/<preset>/`. Configure: `cmake --preset dev` · Build: `cmake --build --preset dev` · Tests: `ctest --preset dev` (or `./build/dev/test/tripsplit_test`)
- Test files are found by a glob at configure time: after adding one, run `cmake --preset dev` again or `ctest` will not list its tests. The same goes for `.hurl` files, which `ctest` runs as API tests (label `api`, `test/CMakeLists.txt`) against a server the `api_server` fixture starts (`scripts/api-server.sh`).
- New build variants go in `CMakePresets.json`, not as ad-hoc `cmake -S . -B ...` commands in scripts or CI.
- API tests: `ctest --preset dev -L api`, or `./scripts/api-test.sh` (own server on a temporary database, prints its log on failure; `--preset`, `--port`, or some `.hurl` files). Against a running server: `hurl --test --variables-file hurl/local.env --glob "hurl/**/*.hurl"`.
- Format: `./scripts/format.sh` · Check only (CI): `./scripts/format.sh --check`.
- Static analysis: `./scripts/tidy.sh` (clang-tidy 22, `.clang-tidy`); CI fails on any finding. Fix the code; disable a check only in `.clang-tidy` with its reason, and silence a single line only with `// NOLINTNEXTLINE(check-name): reason`.
- CI (`.github/workflows/tests.yml`) has three jobs, each building with `-DTRIPSPLIT_WARNINGS_AS_ERRORS=ON`: `lint` (`./scripts/format.sh --check` and `./scripts/tidy.sh`, no build), `sanitize` (ASan + UBSan: unit tests and `./scripts/api-test.sh`) and `coverage`. Do not add a job that runs the same tests in another build without a reason of its own. Changes that only touch `*.md`, `docs/` or `LICENSE` skip CI. CI installs the `Brewfile` through the local composite action `.github/actions/setup` (caches the downloads, skips `brew update`); a new local action also gets its folder in `.github/dependabot.yml`. The Coverage job fails below `MIN_LINE_COVERAGE` (`scripts/coverage.sh`): add tests instead of lowering it. Dependabot updates the GitHub Actions monthly (`.github/dependabot.yml`); pin new actions to a major version (`@v4`).

## Token usage

- Keep responses short: lead with the answer or the proposed change, skip recaps.
- Read only the files and line ranges the task needs; prefer `grep` over reading whole files.
- Show diffs instead of full files, except for new or very small files.
- Ask a short clarifying question instead of exploring speculative approaches.
- Do not generate documentation, summaries, or extra files unless requested.

## Repository discovery

- Use `git ls-files` for audits; include hidden files (`.clang-format`, `.github/`).
- Never read or index `build/`, `models/` (generated) or `.git` internals unless asked.
