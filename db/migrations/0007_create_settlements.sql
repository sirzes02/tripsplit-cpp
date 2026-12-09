-- Payments that settle what one participant owes another, as in the iOS app: "Luis paid Ana 30.00 USD".
-- Deleted with their trip (ON DELETE CASCADE). As with expenses, a participant named by a settlement cannot be deleted:
-- those foreign keys have no ON DELETE action, so SQLite rejects the delete (409 in SqliteParticipantRepository).
CREATE TABLE settlements (
    id                      TEXT PRIMARY KEY NOT NULL,                                  --UUID
    trip_id                 TEXT NOT NULL REFERENCES trips (id) ON DELETE CASCADE,
    from_participant_id     TEXT NOT NULL REFERENCES participants (id),                 -- who paid
    to_participant_id       TEXT NOT NULL REFERENCES participants (id),                 -- who received it
    amount_cents            INTEGER NOT NULL CHECK (amount_cents > 0),                  -- minor units, never REAL
    currency_code           TEXT NOT NULL CHECK (length(currency_code) = 3),            -- ISO-4217 in uppercase: COP, USD
    paid_at                 TEXT NOT NULL,                                              -- ISO-8601 UTC, sent by client
    note                    TEXT,                                                       -- NULL when not given
    created_at              TEXT NOT NULL,                                              -- ISO-8601 UTC
    updated_at              TEXT NOT NULL,                                              -- ISO-8601 UTC
    version                 INTEGER NOT NULL DEFAULT 1,                                 -- optimistic concurrency (ADR 0008)
    CHECK (from_participant_id <> to_participant_id)
);

-- Serves GET /api/v1/trips/{tripId}/settlements (keyset pagination, ADR 0006) and the cascade from trips.
CREATE INDEX settlements_trip_id_created_at_id ON settlements (trip_id, created_at DESC, id DESC);
-- Let SQLite check quickly whether a participant being deleted is still in a settlement.
CREATE INDEX settlements_from_participant_id ON settlements (from_participant_id);
CREATE INDEX settlements_to_participant_id ON settlements (to_participant_id);
