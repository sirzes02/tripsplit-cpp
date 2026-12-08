# 0001. Drogon, C++20 and SQLite

- Status: Accepted
- Date: 2026-12-08

## Context

TripSplit needs an HTTP JSON API for its iOS app: trips now, participants and shared expenses next. The project is
also a way to practice modern C++. The expected load is small (one group of friends per trip), and there is a single
server.

Options considered: a C++ framework (Drogon, Crow, Boost.Beast), or a mainstream backend stack (Node, Go, Swift on
the server). For storage: SQLite or a database server (PostgreSQL).

## Decision

We will use C++20 with Drogon, and SQLite through Drogon's ORM.

- Drogon is asynchronous, supports C++20 coroutines (`drogon::Task<>`, `CoroMapper`), and includes routing, JSON,
  an ORM and a test framework, so few extra libraries are needed.
- SQLite is one file next to the server: nothing to install or run, trivial to reset in development, and fast enough
  for this load.

## Consequences

- Async code uses coroutines; coroutine parameters are taken by value because they may outlive the caller.
- SQLite allows one writer at a time and lives on the server's disk: there is one server instance, and backups mean
  copying the file. Moving to PostgreSQL later means a new `Postgres*Repository` per feature (see
  [0002](0002-feature-layers.md)) and porting the migrations.
- C++ builds are slower and stricter than in other stacks; CMake presets, warnings as errors and sanitizers keep that
  manageable.
- Drogon has no OpenAPI generator, which shaped [0005](0005-hurl-api-docs.md).
