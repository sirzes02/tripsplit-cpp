#!/bin/bash
# Regenerates the ORM classes in models/ (drogon_ctl create model) from db/migrations:
#   ./scripts/generate-models.sh
# Applies every migration to a temporary database, so data/tripsplit.db is neither needed nor touched.
# Run it after adding a migration that changes a table listed in models/model.json ("tables").
set -euo pipefail
cd "$(dirname "$0")/.."

WORK_DIR="$(mktemp -d)"
trap 'rm -rf "$WORK_DIR"' EXIT

for migration in db/migrations/*.sql; do
    sqlite3 "$WORK_DIR/schema.db" <"$migration"
done

mkdir "$WORK_DIR/models"
sed "s|\"filename\": *\"[^\"]*\"|\"filename\": \"$WORK_DIR/schema.db\"|" models/model.json >"$WORK_DIR/models/model.json"

drogon_ctl create model "$WORK_DIR/models"
cp "$WORK_DIR"/models/*.h "$WORK_DIR"/models/*.cc models/

echo "✅ models/ regenerated:"
ls models/*.h
