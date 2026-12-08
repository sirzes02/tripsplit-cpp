-- Users of TripSplit: identity only (name and email), no credentials yet.
-- The validator stores the email trimmed and in lowercase; COLLATE NOCASE keeps it unique even if a row skips that.
CREATE TABLE users (
    id              TEXT PRIMARY KEY NOT NULL,              -- UUID
    name            TEXT NOT NULL,
    email           TEXT NOT NULL UNIQUE COLLATE NOCASE,
    created_at      TEXT NOT NULL,                          -- ISO-8601 UTC
    updated_at      TEXT NOT NULL,                          -- ISO-8601 UTC
    version         INTEGER NOT NULL DEFAULT 1              -- optimistic concurrency (docs/adr/0008)
);

-- Serves GET /api/v1/users: ORDER BY created_at DESC, id DESC plus the keyset condition of each page.
CREATE INDEX users_created_at_id ON users (created_at DESC, id DESC);
