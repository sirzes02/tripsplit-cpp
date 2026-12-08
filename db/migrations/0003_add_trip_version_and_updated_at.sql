-- Optimistic concurrency (docs/adr/0008-optimistic-concurrency.md): version starts at 1 and goes up by one on every
-- update; it is the trip's ETag. updated_at records when the trip last changed.
ALTER TABLE trips ADD COLUMN updated_at TEXT NOT NULL DEFAULT ''; -- ISO-8601 UTC, set by the server
UPDATE trips SET updated_at = created_at;
ALTER TABLE trips ADD COLUMN version INTEGER NOT NULL DEFAULT 1;
