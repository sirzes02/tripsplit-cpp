# Contributing

How to work on TripSplit API: set up, make a change, check it and commit it. What the API does and how it is built is
in the [README](README.md); the project's coding rules are in [AGENTS.md](AGENTS.md) (they apply to people too) and
its design decisions in [docs/adr/](docs/adr/).

## Setting up

```sh
./scripts/setup.sh
```

It installs the missing tools of the `Brewfile` (it never upgrades what you have), checks that clang-format is the
version CI uses, installs clang-tidy with pip, turns on the git hooks (`git config core.hooksPath scripts/hooks`),
builds the `dev` preset and runs the tests. It is safe to run again, for example after the `Brewfile` changes.

A new tool the project needs goes in the `Brewfile`: CI installs the same list (`.github/actions/setup`).

## Editor

VS Code suggests its extensions when you open the project folder (`.vscode/extensions.json`):

- **clangd** for completion, navigation and live warnings, including clang-tidy's (see [Static analysis](#static-analysis)).
  It reads the `compile_commands.json` of the `dev` preset (`.clangd`), so `setup.sh` or `cmake --preset dev` must
  have run once. Keep the Microsoft C/C++ IntelliSense engine disabled: the two clash.
- **CodeLLDB** for debugging. `F5` builds and debugs the server, all the tests or one test by its `DROGON_TEST` name
  (`.vscode/launch.json`).
- **CMake Tools** and **EditorConfig**.

`Cmd+Shift+B` builds the `dev` preset, and Terminal > Run Task runs the tests, the API tests, the server, the formatter
and clang-tidy (`.vscode/tasks.json`). The Testing tab (CMake Tools) lists every test, the API tests included as
`api/<feature>/<file>`, and runs any of them on its own.

To see why an API test failed on the server side, read `build/dev/api-test/server.log`, or run the file with
`./scripts/api-test.sh hurl/<feature>/<file>.hurl`, which prints the server log when it fails.

`.editorconfig` sets UTF-8, LF line endings, a final newline and the indentation of the files clang-format does not
handle (4 spaces; 2 in YAML). CLion and most other editors read it on their own.

## Before you push

CI runs these on every pull request; running them first saves a round trip:

```sh
./scripts/format.sh --check    # formatting (the pre-commit hook formats staged files already)
./scripts/tidy.sh              # static analysis
ctest --preset dev             # unit, integration and API tests (hurl/)
```

CI runs the tests and API tests with the `sanitize` preset (ASan + UBSan) and with coverage, which fails below the
minimum in `scripts/coverage.sh` (README, Coverage). Every CI build turns warnings into errors: to see the same locally,
configure with `cmake --preset dev -DTRIPSPLIT_WARNINGS_AS_ERRORS=ON`.

A change to a route updates its requests in `hurl/<feature>/`, its `documentation()` in the controller and, for its
bodies, the DTO's `schema()` / `inputSchema()` (named by type: `body<TripDto>()`); then `./scripts/openapi.sh` rewrites `docs/openapi.json`, which you
commit with the change (ctest fails until you do). A change to how the project is built gets an ADR
(`docs/adr/template.md`).

## Formatting

`.clang-format` decides the format, and clang-format 23 applies it: other major versions format differently.

```sh
./scripts/format.sh            # format every file
./scripts/format.sh --check    # only report, as CI does
```

The pre-commit hook formats the staged C++ files and stages the result. It refuses a file with both staged and
unstaged changes, since formatting it would mix them.

## Static analysis

`clang-tidy` checks the project's own code with the rules in `.clang-tidy` (`test/.clang-tidy` relaxes three of them
that clash with the Drogon test macros). Every finding is an error, and CI fails on any. `setup.sh` installs it with
pip, a small package that does not touch Homebrew or Xcode, at the version CI uses; by hand:

```sh
pip3 install --user clang-tidy==22.1.8
```

```sh
./scripts/tidy.sh                                  # every file
./scripts/tidy.sh src/shared/db/TripScope.cc       # only some files
```

clangd shows the same findings in the editor as you type (`.clangd` turns on the checks it skips by default). Its
clang-tidy comes with clangd (Xcode's is version 21), so a check new in 22 may only show up in `./scripts/tidy.sh` and CI.

A finding is fixed in the code. When a check is wrong for this project, it is disabled in `.clang-tidy` with the reason
next to it; a single line that has to stay as it is gets `// NOLINTNEXTLINE(check-name): reason`.

## Commits

The commit-msg hook checks the Conventional Commits format:

```text
type: short description
type(scope): short description
```

Allowed types are `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`, and `revert`.
For example: `feat(trips): add trip creation endpoint`. Keep the subject short, and list what changed in the body.
