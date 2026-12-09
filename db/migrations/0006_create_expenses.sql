-- Expenses of a trip, as in the iOS app: what was paid, which participant paid it and how it is split.
-- Both tables are deleted with their trip (ON DELETE CASCADE). A participant named by an expense cannot be deleted:
-- those foreign keys have no ON DELETE action, so SQLite rejects the delete (409 in SqliteParticipantRepository).
-- Deleting the trip still works: SQLite checks them at the end of the statement, after the cascade removed the expenses.
CREATE TABLE expenses (
    id                      TEXT PRIMARY KEY NOT NULL,                              -- UUID
    trip_id                 TEXT NOT NULL REFERENCES trips (id) ON DELETE CASCADE,
    paid_by_participant_id  TEXT NOT NULL REFERENCES participants (id),
    description             TEXT NOT NULL,
    amount_cents            INTEGER NOT NULL CHECK (amount_cents > 0),              -- minor units, never REAL
    currency_code           TEXT NOT NULL CHECK (length(currency_code) = 3),        -- ISO-4217 in uppercase: COP, USD
    occurred_at             TEXT NOT NULL,                                          -- ISO-8601 UTC, sent by client
    created_at              TEXT NOT NULL,                                          -- ISO-8601 UTC
    updated_at              TEXT NOT NULL,                                          -- ISO-8601 UTC
    version                 INTEGER NOT NULL DEFAULT 1                              -- optimistic concurrency (ADR 0008)
);

-- Serves GET /api/v1/trips/{tripId}/expenses (keyset pagination, ADR 0006) and the cascade from trips.
CREATE INDEX expenses_trip_id_created_at_id ON expenses (trip_id, created_at DESC, id DESC);
-- Lets SQLite check quickly whether a participant being deleted still pays an expense.
CREATE INDEX expenses_paid_by_participant_id ON expenses (paid_by_participant_id);

-- How each expense is split. The rows of an expense are replaced whole every time the expense is updated.
CREATE TABLE expense_shares (
    expense_id              TEXT NOT NULL REFERENCES expenses (id) ON DELETE CASCADE,
    participant_id          TEXT NOT NULL REFERENCES participants (id),
    share_basis_points      INTEGER NOT NULL CHECK (share_basis_points BETWEEN 1 AND 10000),    -- 10000 = 100%
    amount_owed_cents       INTEGER NOT NULL CHECK (amount_owed_cents >= 0),                    -- computed by the server
    PRIMARY KEY (expense_id, participant_id)
);

CREATE INDEX expense_shares_participant_id ON expense_shares (participant_id);
