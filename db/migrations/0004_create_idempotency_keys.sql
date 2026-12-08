-- Idempotency-Key support (docs/adr/0009-idempotency-keys.md): the first request with a key stores its response here,
-- and retries with the same key get that response back instead of running again. Rows expire after 24 hours.
CREATE TABLE idempotency_keys (
    idempotency_key TEXT PRIMARY KEY NOT NULL,  -- sent by the client
    fingerprint     TEXT NOT NULL,              -- SHA-256 of method, path and body: the same key must mean the same request
    status          INTEGER,                    -- NULL while the first request is still running
    content_type    TEXT,
    body            TEXT,
    headers         TEXT,                       -- JSON object with the replayed headers (ETag, Location)
    created_at      TEXT NOT NULL               -- ISO-8601 UTC
);

CREATE INDEX idempotency_keys_created_at ON idempotency_keys (created_at);
