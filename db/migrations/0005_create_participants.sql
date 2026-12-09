-- Participants of a trip: the people who share its expenses, as in the iOS app. Each one belongs to a single trip and
-- is deleted with it. No accounts or credentials: a participant is a name and, optionally, an email.
-- The email is unique within its trip (docs/adr/0010-unique-constraints.md): the validator stores it trimmed and in
-- lowercase, and COLLATE NOCASE keeps it unique even if a row skips that. NULLs never clash, so many participants
-- can have no email.
CREATE TABLE participants (
    id              TEXT PRIMARY KEY NOT NULL,                                  -- UUID
    trip_id         TEXT NOT NULL REFERENCES trips (id) ON DELETE CASCADE,
    name            TEXT NOT NULL,
    email           TEXT COLLATE NOCASE,                                        -- NULL when not given
    created_at      TEXT NOT NULL,                                              -- ISO-8601 UTC
    updated_at      TEXT NOT NULL,                                              -- ISO-8601 UTC
    version         INTEGER NOT NULL DEFAULT 1,                                 -- optimistic concurrency (docs/adr/0008)
    UNIQUE (trip_id, email)
);

-- Serves GET /api/v1/trips/{tripId}/participants: WHERE trip_id = ? ORDER BY created_at DESC, id DESC plus the keyset
-- condition of each page. It also serves the trip_id lookups of ON DELETE CASCADE.
CREATE INDEX participants_trip_id_created_at_id ON participants (trip_id, created_at DESC, id DESC);
