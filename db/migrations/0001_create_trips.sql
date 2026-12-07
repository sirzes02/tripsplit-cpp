CREATE TABLE IF NOT EXISTS trips (
    id              TEXT PRIMARY KEY NOT NULL,  -- UUID
    name            TEXT NOT NULL,
    destination     TEXT NOT NULL,
    start_date      TEXT NOT NULL,              -- YYYY-MM-DD
    end_date        TEXT NOT NULL,              -- YYYY-MM-DD
    created_at      TEXT NOT NULL,              -- ISO-8601 UTC
    CHECK (end_date >= start_date)
);