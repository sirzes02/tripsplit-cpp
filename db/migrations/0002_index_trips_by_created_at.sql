-- Serves GET /api/v1/trips: ORDER BY created_at DESC, id DESC plus the keyset condition of each page,
-- so SQLite reads only the rows of the page instead of sorting the whole table.
CREATE INDEX trips_created_at_id ON trips (created_at DESC, id DESC);
