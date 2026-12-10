# TripSplit API

TripSplit API is the C++ backend for TripSplit, built with [Drogon](https://github.com/drogonframework/drogon).

## Quick start

On macOS with [Homebrew](https://brew.sh) (on Windows, see [Windows](#windows)):

```sh
git clone <repository-url> tripsplit && cd tripsplit
./scripts/setup.sh        # tools, git hooks, build and tests, in one go
./build/dev/tripsplit     # the server, on http://localhost:5555
./scripts/api-test.sh     # the API tests, against a server of their own
```

`setup.sh` installs the missing tools of the `Brewfile` (it never upgrades what you have), installs clang-tidy with
pip, turns on the git hooks, builds the `dev` preset and runs the tests. Run it again whenever you like: it skips what
is already done.

In VS Code, open the project folder and install the recommended extensions. `Cmd+Shift+B` builds, Terminal > Run Task
runs the tests, the server, the formatter and clang-tidy, and `F5` debugs the server or the tests.

How to format, analyze, test and commit a change is in [CONTRIBUTING.md](CONTRIBUTING.md).

## Requirements

All of them are in the `Brewfile`, which `./scripts/setup.sh` and CI install, except clang-tidy (pip).

- C++20 compiler (Apple Clang or Clang)
- Drogon 1.9.14, CMake 3.25 or later, Ninja
- clang-format 23. Formatting output changes between major versions; keep local and CI versions in sync.
- clang-tidy 22.1.8 for static analysis ([CONTRIBUTING.md](CONTRIBUTING.md#static-analysis))

## Building and running

Build and start the server from the project directory (it reads `config.json`, `data/` and `db/migrations/` from there):

```sh
cmake --preset dev
cmake --build --preset dev
./build/dev/tripsplit
```

Development builds also know where the project is: started from another folder, such as `build/dev/` by an IDE's run
button, the server moves to the project folder and says so in its first log line. Release builds run from the folder
they are started in, with its own `config.json`.

The build is defined by presets in `CMakePresets.json` (CMake ≥ 3.25). Each one builds in its own `build/<preset>/`
folder:

| Preset     | Build type | For                                                                  |
| ---------- | ---------- | -------------------------------------------------------------------- |
| `dev`      | Debug      | Day-to-day work; clangd reads its `compile_commands.json`            |
| `sanitize` | Debug      | Finding memory errors and undefined behavior (ASan + UBSan)          |
| `coverage` | Debug      | Coverage instrumentation; used by `./scripts/coverage.sh`            |
| `release`  | Release    | Optimized binary to deploy, with warnings as errors                  |

List them with `cmake --list-presets`. Extra options go after the preset: `cmake --preset dev -DTRIPSPLIT_WARNINGS_AS_ERRORS=ON`.

The server listens on port 5555. Check it with:

```sh
curl http://localhost:5555/health
```

### Health checks

- `GET /health` (liveness): the process is up. It never touches the database, and it reports the running `version`
  and `commit`.
- `GET /health/ready` (readiness): `200 {"status":"ready"}` when the database answers, `503 {"status":"not_ready"}`
  otherwise, with the result of each check under `checks`. Use it to decide whether to send traffic to the server.

The version comes from `project(tripsplit VERSION x.y.z)` in `CMakeLists.txt`; bump it there when releasing. The commit
is read when CMake configures, so in a local build it may lag behind until you run `cmake --preset dev` again.

The build uses `-Wall -Wextra -Wpedantic` plus `-Wshadow`, `-Wconversion`, `-Wsign-conversion`,
`-Wnon-virtual-dtor`, `-Wold-style-cast`, `-Wimplicit-fallthrough` and `-Wnull-dereference` (the list, with what
each one catches, is in `CMakeLists.txt`); code must compile without warnings. Generated `models/` are excluded. Two CMake options make the build
stricter:

| Option                         | Effect                                                                 |
| ------------------------------ | ---------------------------------------------------------------------- |
| `TRIPSPLIT_WARNINGS_AS_ERRORS` | Adds `-Werror`: any warning fails the build. Always on in CI.          |
| `TRIPSPLIT_SANITIZE`           | Builds with AddressSanitizer and UndefinedBehaviorSanitizer. The program stops at the first memory error (use after free, out-of-bounds access...) or undefined behavior and prints where it happened. |

The `sanitize` preset turns it on in its own folder, since that build is slower:

```sh
cmake --preset sanitize
cmake --build --preset sanitize
ctest --preset sanitize
```

`ctest --preset sanitize` sets `ASAN_OPTIONS=detect_container_overflow=0`: Drogon from Homebrew is not built with
ASan, and a `std::vector` filled partly by our code and partly by `libdrogon` looks like an overflow to ASan when it is
not. Set it too when running `./build/sanitize/tripsplit` or the test binary by hand.

CI runs three jobs in parallel, all with warnings as errors: Lint (formatting and clang-tidy, without building),
Sanitizers (the unit and API tests with ASan + UBSan) and Coverage (the same tests, instrumented, with a minimum line
coverage). A new push to the same branch cancels the run still going, and changes that only touch documentation
(`*.md`, `docs/`) skip CI.

Dependabot (`.github/dependabot.yml`) opens one pull request a month when the GitHub Actions used by the workflows
have new versions.

## Configuration

`config.json` holds the defaults for local development. These environment variables override them:

| Variable              | Overrides                   | Default             | Values                                         |
| --------------------- | --------------------------- | ------------------- | ---------------------------------------------- |
| `TRIPSPLIT_PORT`      | `listeners[0].port`         | `5555`              | 1–65535                                        |
| `TRIPSPLIT_DB_PATH`   | `db_clients[0].filename`    | `data/tripsplit.db` | Path to the SQLite file                        |
| `TRIPSPLIT_LOG_LEVEL` | `app.log.log_level`         | `INFO`              | `TRACE`, `DEBUG`, `INFO`, `WARN`, `ERROR`, `FATAL` |
| `TRIPSPLIT_THREADS`   | `app.number_of_threads`     | `1`                 | 0–256 (`0` = one per CPU core)                 |

For example:

```sh
TRIPSPLIT_PORT=8080 TRIPSPLIT_LOG_LEVEL=DEBUG ./build/dev/tripsplit
```

A database query that takes longer than 10 seconds (`db_clients[0].timeout`) fails and the request gets a `500`,
instead of keeping its connection busy forever: the pool has a single connection.

An empty variable counts as unset. If a value is invalid, the server logs which variable is wrong and exits.

## Request logs and request ids

Every response has an `X-Request-Id` header. If the client sends a valid `X-Request-Id` (up to 128 letters, digits,
`.`, `_`, `:` or `-`), the same value is returned; otherwise the server generates a UUID. Send your own id from the
app to find a request in the server logs.

At `INFO` level or lower, the server writes one JSON line per request:

```json
{"durationMs":1.284,"method":"GET","path":"/api/v1/trips","requestId":"5f0c…","status":200,"time":"2026-12-08T10:00:00.123456Z"}
```

`path` never includes the query string. Unexpected errors (500) are logged with the same id:
`[5f0c…] GET /api/v1/trips failed: ...`. To read only the access lines:

```sh
./build/dev/tripsplit | grep '^{' | jq 'select(.status >= 400)'
```

## Database migrations

The SQLite database (`data/tripsplit.db`) is not committed. On startup, before accepting requests, the server creates it
if needed and applies the pending migrations from `db/migrations/` in filename order. Each migration runs in its own
transaction and is recorded in the `schema_migrations` table; if one fails, it is rolled back and the server exits.

To change the schema, add a new file named `NNNN_description.sql` (for example `0002_create_participants.sql`). Never
edit a migration that has already been applied: add a new one instead.

Check which migrations are applied with:

```sh
sqlite3 data/tripsplit.db "SELECT * FROM schema_migrations"
```

### SQLite settings

| Setting                 | Where                                           | Why                                                        |
| ----------------------- | ----------------------------------------------- | ---------------------------------------------------------- |
| `journal_mode = WAL`    | Set once by the migrator (stored in the file)   | Reads do not block writes, and writes do not block reads   |
| `foreign_keys = ON`     | Every connection (`shared/db/SqlitePragmas.h`)  | Enforces `REFERENCES`; SQLite ignores them by default      |
| `busy_timeout = 5000`   | Every connection                                | Waits up to 5 s for a lock instead of "database is locked" |
| `synchronous = NORMAL`  | Every connection                                | Fast and safe with WAL; a power cut may lose the last commits |

Per-connection settings are added in code (`AppConfig`), so they cannot be lost by editing `config.json`. WAL mode
keeps two extra files next to the database (`tripsplit.db-wal`, `tripsplit.db-shm`): copy all three together, or
back up with `sqlite3 data/tripsplit.db ".backup backup.db"`.

Migrations run with foreign keys off (table rebuilds need it); after applying them, the migrator runs
`PRAGMA foreign_key_check` and stops the server if any row breaks a foreign key.

## Architecture

The reasons behind the main design choices (stack, layers, migrations, errors, API docs, pagination, logs) are
recorded in [`docs/adr/`](docs/adr/README.md), along with the API conventions (optimistic concurrency, idempotency
keys, unique values).

Each feature lives in `src/features/<feature>/` and is split into three layers:

- `domain`: models, validators, repository interfaces, use cases and services (domain logic several use cases share,
  such as `ExpenseSplitter`). Pure C++, no Drogon includes.
- `data`: `Sqlite*Repository` implementations and mappers on top of the Drogon ORM.
- `api`: controllers and DTOs that translate between JSON and the domain.

Code shared by every feature lives outside `features/`:

```text
src/
├── app/                 configuration, dependency wiring, build info
├── api/                 HTTP pieces every controller uses
│   ├── ErrorResponses     standard error body, Drogon's own errors
│   ├── ExceptionHandler   domain error codes → HTTP status codes (one table)
│   ├── RequestBody        requireJsonBody: the request body as JSON, or 400
│   ├── Responses          makeVersionedResponse (body + ETag), makeNoContentResponse (204)
│   ├── concurrency/       ETag: version ↔ ETag / If-Match
│   ├── idempotency/       IdempotentRequests: Idempotency-Key on POST
│   ├── json/              JsonFields: requireObject, requireString, requireDate, ... for DTOs
│   ├── logging/           RequestLogging: X-Request-Id and one JSON log line per request
│   └── pagination/        PageQuery (?limit=&cursor=), PageJson ({ items, nextCursor }), CursorCodec
├── shared/              helpers with no HTTP
│   ├── db/                SqliteMigrator, SqlitePragmas, and the Sqlite*Repository helpers: KeysetPage
│   │                      (findPage), VersionedRows (find or check by id, within a trip for nested resources;
│   │                      versioned delete, 412 check), SqliteErrors (broken UNIQUE / FOREIGN KEY), StoredValues,
│   │                      TripScope (rows of a trip: inTrip, requireTrip, requireParticipantsOfTrip)
│   ├── errors/            DomainError, ValidationError, NotFoundError, ConflictError, VersionConflictError
│   ├── idempotency/       IdempotencyStore and its SQLite implementation
│   ├── ids/               IdGenerator, UuidV7Generator: time-ordered ids for new entities
│   ├── pagination/        Cursor, Page<T>, PageRequest (limit rules)
│   ├── text/              trim, toLowerAscii, toUpperAscii, characterCount
│   ├── time/              date and timestamp formats, Clock (SystemClock in the server)
│   └── validation/        requireText (required text with a maximum length), Money (amountCents, currencyCode)
└── features/<feature>/  domain, data and api of each feature
```

A paginated list only needs a one-line `findPage` in the repository, built on `shared::findKeysetPage`: the controller
reads the request with `api::PageQuery`, the use case gets a `shared::PageRequest`, and the response is written with
`api::PageJson`.

`AppDependencies` (`src/app/`) builds repositories and use cases once. Each feature groups its use cases in a
`<Feature>UseCases` struct (`TripUseCases`, `ParticipantUseCases`, `ExpenseUseCases`, `SettlementUseCases`) that its
controller receives whole. `main.cc` creates the controllers from it and registers them with `drogon::app().registerController(...)`.
Async work uses C++20 coroutines (`drogon::Task<>`, `co_await`).

`models/` contains ORM classes generated by `drogon_ctl`. Do not edit them by hand: after a migration that changes a
table, run `./scripts/generate-models.sh`. It applies every migration to a temporary database and regenerates the
classes of the tables listed in `models/model.json`, without touching `data/tripsplit.db`.

## Running tests

```sh
cmake --build --preset dev
ctest --preset dev
```

`ctest` runs each `DROGON_TEST` as its own test, and each `hurl/**/*.hurl` file as an API test (`api/trips/crud`, ...),
and shows the output of the ones that fail. They also show up in the Testing tab of VS Code (CMake Tools). Run only some
with `ctest --preset dev -R <regex>`, only the API tests with `-L api`, or everything else with `-LE api`; add
`--parallel 8` to use more cores. To run the C++ tests in one process, call the binary directly:
`./build/dev/test/tripsplit_test` or `./build/dev/test/tripsplit_test -r TripValidatorRejectsBlankName`.

Tests use the Drogon test framework (`DROGON_TEST`). There are two kinds:

- **Unit tests** for use cases, validators, DTOs and helpers. Use cases get `*Spy` doubles from `test/mocks/` instead of
  a database.
- **Integration tests** for the `Sqlite*` classes, against a real database. `test/test_main.cc` creates a temporary
  SQLite file, applies the real migrations and registers it as the `test` DB client
  (`tripsplit::testsupport::kTestDbClientName`); the file is deleted when the tests end. Each test calls
  `clearTable(...)` first, so tests do not depend on each other.

### Coverage

```sh
./scripts/coverage.sh
```

Builds the `coverage` preset (`build/coverage/`) and runs both kinds of tests: the unit and
integration tests, and the API tests (`./scripts/api-test.sh`) against an instrumented server on port 5599 with a
temporary database, so it does not clash with a development server. It merges both results, prints the
covered lines, functions and branches per file of `src/`, and writes an HTML report to
`build/coverage/coverage/index.html`. Requires `hurl`.

The script fails if line coverage drops below the minimum set in `scripts/coverage.sh` (`MIN_LINE_COVERAGE`); to try
another value locally, run `TRIPSPLIT_MIN_LINE_COVERAGE=90 ./scripts/coverage.sh`. When coverage goes up, raise the
minimum in the same change, so it cannot quietly drop back.

In CI, the Coverage job shows the summary on the run page, uploads the HTML report as the `coverage-report` artifact
and fails below the minimum.

## API documentation

The API is documented with [Hurl](https://hurl.dev) files in `hurl/`. Each file is plain text with real requests and
the responses they must return, so it works as both documentation and integration tests: if an endpoint changes and
its file does not, CI fails.

```text
hurl/
├── local.env              # variables for a local server (host)
├── health.hurl            # GET /health and /health/ready
├── trips/
│   ├── crud.hurl          # create, list, get, update and delete a trip
│   ├── pagination.hurl    # limit, cursor and their errors
│   ├── idempotency.hurl   # Idempotency-Key retries, reuse and invalid keys
│   └── errors.hurl        # 400, 404, 405 and 412 responses
├── participants/
│   ├── crud.hurl          # create, list, get, update and delete a participant of a trip
│   ├── pagination.hurl    # limit, cursor and their errors
│   ├── idempotency.hurl   # a retry returns the same participant instead of a 409
│   └── errors.hurl        # 400, 404, 409 (email already used) and 412 responses
└── expenses/
    ├── crud.hurl          # create, list, get, update and delete an expense with its shares
    ├── pagination.hurl    # limit, cursor and their errors
    ├── idempotency.hurl   # a retry returns the same expense instead of a duplicate
    └── errors.hurl        # 400 (money, currency, shares, participants), 404 and 412 responses
└── settlements/
    ├── crud.hurl          # create, list, get, update and delete a payment between two participants
    ├── pagination.hurl    # limit, cursor and their errors
    ├── idempotency.hurl   # a retry returns the same settlement instead of a duplicate
    └── errors.hurl        # 400 (participants, money, currency, note), 404 and 412 responses
```

### Conventions

- Base path: `/api/v1/<feature>`; what belongs to a trip goes under it (`/api/v1/trips/{tripId}/participants`).
  Request and response bodies are JSON; send `Content-Type: application/json`.
- Dates use `YYYY-MM-DD`; timestamps (`createdAt`) are ISO-8601 UTC.
- `PUT` replaces the whole resource: send every field.
- Editable resources have a `version` (1 when created, +1 on every update), also sent as the `ETag` header (`"3"`).
  Send it back in `If-Match` on `PUT`/`DELETE` so you never overwrite someone else's change: if the resource changed
  in the meantime, the server answers `412 version_conflict` and changes nothing; get it again and retry. Without
  `If-Match`, the last write wins.
- `POST` accepts an optional `Idempotency-Key` header (a UUID per operation). If the response is lost, retry with
  the same key: you get the first response again (`Idempotent-Replayed: true`) instead of a duplicate. Reusing a key
  for a different body is `422 idempotency_key_reused`; retrying while the first request is still running is
  `409 request_in_progress`. Keys are remembered for 24 hours. See the `idempotency.hurl` file of each feature.
- Lists are paginated with a cursor, newest first:

  ```text
  GET /api/v1/trips?limit=20                       → { "trips": [...], "nextCursor": "MjAyNi0x..." }
  GET /api/v1/trips?limit=20&cursor=MjAyNi0x...    → { "trips": [...], "nextCursor": null }
  ```

  `limit` is 1–100 (default 20). Pass the `nextCursor` of a response to get the next page; `null` means there are no
  more. The cursor is opaque: do not build or modify it. Items created while paginating do not shift the pages, so no
  item is repeated or skipped. The lists under a trip (`participants`, `expenses`, `settlements`) work the same way,
  with the items under `"participants"`, `"expenses"` and `"settlements"`.
- Errors always have this shape:

  ```json
  { "error": { "code": "validation_error", "message": "endDate must be on or after startDate" } }
  ```

  | Status | `code`               | When                                        |
  | ------ | -------------------- | ------------------------------------------- |
  | 400    | `validation_error`   | Invalid JSON, wrong field type, rule broken |
  | 404    | `not_found`          | The resource or the route does not exist    |
  | 405    | `method_not_allowed` | The route exists, but not with that method  |
  | 409    | `conflict`           | A unique value is taken (an email in a trip), or a participant to remove is in an expense or a settlement |
  | 409    | `request_in_progress` | Same `Idempotency-Key` while the first request runs |
  | 412    | `version_conflict`   | `If-Match` has an old version               |
  | 413    | `payload_too_large`  | The body is larger than 1 MB                |
  | 422    | `idempotency_key_reused` | `Idempotency-Key` already used for another request |
  | 500    | `internal_error`     | Unexpected error; details are only logged   |

  Errors generated by Drogon itself (unknown routes, wrong methods) are converted to this shape in
  `src/api/ErrorResponses.cc`.
- Text fields (a trip's `name` and `destination`, a participant's `name`) are trimmed before they are validated and stored,
  and must have 1 to 64 characters (characters, not bytes: `"Bogotá"` counts 6).
- A participant belongs to one trip and is deleted with it. Its `email` is optional (missing, `null` or blank means
  none). When given, it is trimmed and stored in lowercase, has at most 254 characters, must look like an address
  (`name@domain.tld`) and must be unique within the trip: another participant of the trip with the same email is
  `409 conflict`.
- Everything under `/api/v1/trips/{tripId}/` belongs to that trip: asking for it through another trip, or through a
  trip that does not exist, is `404 not_found`. Listing or creating under an unknown trip says `trip not found`; a
  single item (`GET`, `PUT`, `DELETE` of `.../participants/{participantId}`, `.../expenses/{expenseId}` or
  `.../settlements/{settlementId}`) says `participant not found`, `expense not found` or `settlement not found` either
  way, without a second query to tell the two cases apart.
- A participant named by an expense (as payer or in its shares) or by a settlement cannot be removed: `409 conflict`.
  Change or delete those first. Deleting the trip deletes everything in it.
- Money is an integer number of cents (`amountCents`, 1 to 10^12), never a decimal; `currencyCode` is a 3-letter
  ISO 4217 code, stored in uppercase. An expense is split in `shares`: each says which part a participant owes in
  basis points (`shareBasisPoints`, 10000 = 100 %), all of them adding up to 10000, with no participant twice. The
  server computes each `amountOwedCents` so they add up to `amountCents` exactly (docs/adr/0012). The payer and the
  participants of the shares must be participants of the trip (`400 validation_error` otherwise).
- A settlement records that `fromParticipantId` paid `toParticipantId` `amountCents` in `currencyCode` at `paidAt`,
  with an optional `note` (trimmed, at most 200 characters; missing, `null` or blank means none, returned as `null`).
  Both must be different participants of the trip (`400 validation_error` otherwise). It is not checked against what
  is owed: partial payments and overpayments are allowed (docs/adr/0013).

### Endpoints

| Method   | Path                     | Success | Description           |
| -------- | ------------------------ | ------- | --------------------- |
| `GET`    | `/health`                | 200     | Liveness, version and commit |
| `GET`    | `/health/ready`          | 200/503 | Readiness (database)  |
| `GET`    | `/api/v1/trips`          | 200     | List trips (paginated) |
| `POST`   | `/api/v1/trips`          | 201     | Create a trip         |
| `GET`    | `/api/v1/trips/{tripId}` | 200     | Get a trip            |
| `PUT`    | `/api/v1/trips/{tripId}` | 200     | Replace a trip        |
| `DELETE` | `/api/v1/trips/{tripId}` | 204     | Delete a trip         |
| `GET`    | `/api/v1/trips/{tripId}/participants`                 | 200 | List the trip's participants (paginated) |
| `POST`   | `/api/v1/trips/{tripId}/participants`                 | 201 | Add a participant to the trip |
| `GET`    | `/api/v1/trips/{tripId}/participants/{participantId}` | 200 | Get a participant |
| `PUT`    | `/api/v1/trips/{tripId}/participants/{participantId}` | 200 | Replace a participant |
| `DELETE` | `/api/v1/trips/{tripId}/participants/{participantId}` | 204 | Remove a participant |
| `GET`    | `/api/v1/trips/{tripId}/expenses`                     | 200 | List the trip's expenses with their shares (paginated) |
| `POST`   | `/api/v1/trips/{tripId}/expenses`                     | 201 | Add an expense to the trip |
| `GET`    | `/api/v1/trips/{tripId}/expenses/{expenseId}`         | 200 | Get an expense |
| `PUT`    | `/api/v1/trips/{tripId}/expenses/{expenseId}`         | 200 | Replace an expense and its shares |
| `DELETE` | `/api/v1/trips/{tripId}/expenses/{expenseId}`         | 204 | Delete an expense |
| `GET`    | `/api/v1/trips/{tripId}/settlements`                  | 200 | List the trip's settlements (paginated) |
| `POST`   | `/api/v1/trips/{tripId}/settlements`                  | 201 | Record a payment between two participants |
| `GET`    | `/api/v1/trips/{tripId}/settlements/{settlementId}`   | 200 | Get a settlement |
| `PUT`    | `/api/v1/trips/{tripId}/settlements/{settlementId}`   | 200 | Replace a settlement |
| `DELETE` | `/api/v1/trips/{tripId}/settlements/{settlementId}`   | 204 | Delete a settlement |

Open the `.hurl` files for the exact request bodies and responses.

### Running the API tests

```sh
./scripts/api-test.sh                          # every file
./scripts/api-test.sh hurl/trips/crud.hurl     # only some files
```

The script builds the `dev` preset, starts its own server on port 5556 with an empty temporary database
(`scripts/api-server.sh`), runs Hurl and stops the server; if a test fails, it prints the server log. It does not touch
your development server or its data.

`ctest` runs the same files, one test per file, against a server it starts and stops itself (a CTest fixture) on port
5558 (`-DTRIPSPLIT_API_TEST_PORT=...`) with an empty database in `build/<preset>/api-test/`; its log stays in
`build/<preset>/api-test/server.log`. CI runs them that way. A new `.hurl` file shows up after `cmake --preset dev`.

To send requests to the server you started yourself (`./build/dev/tripsplit`, port 5555):

```sh
hurl --test --variables-file hurl/local.env --glob "hurl/**/*.hurl"
```

```sh
# Send the requests of one file and print the last response body
hurl --variables-file hurl/local.env hurl/health.hurl

# Run only the first request of a file, showing headers and bodies
hurl --variables-file hurl/local.env --to-entry 1 --verbose hurl/trips/crud.hurl

# Generate a browsable HTML report
hurl --test --variables-file hurl/local.env --glob "hurl/**/*.hurl" --report-html build/hurl-report
```

Against your own server, the requests use its database: each file deletes what it creates, but a failed run can
leave rows behind.

### Adding an endpoint

Add its requests to `hurl/<feature>/` in the same change: the happy path in `crud.hurl` and each error case in
`errors.hurl`. Use `[Captures]` to reuse values such as ids between requests, and keep a `#` comment above each request
saying what it does.

## Windows

The recommended setup is [WSL 2](https://learn.microsoft.com/windows/wsl/install) with Ubuntu: inside WSL, install the
tools with Homebrew for Linux (or `apt`) and follow this README unchanged. A server started in WSL is reachable from
Windows at `http://localhost:5555`.

If you only need to call the API (for example, to work on a client), install Hurl natively:

```powershell
winget install Orange-OpenSource.Hurl
```

The `hurl` commands above work the same in PowerShell, since Hurl expands `--glob` itself. The shell snippets in this
README (`scripts/*.sh`, git hooks) need WSL or Git Bash.

`.gitattributes` makes Git check out every text file with LF line endings, also on Windows, so scripts and hooks do
not break with CRLF. Keep your editor on LF (`.editorconfig` already asks for it).

## License

Copyright (c) 2026 Santi. All rights reserved. See [LICENSE](LICENSE).