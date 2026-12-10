#!/bin/bash
# Writes docs/openapi.json, the OpenAPI document the server generates from the code (docs/adr/0014), or checks it:
#   ./scripts/openapi.sh                        build, start a server of its own and save its /openapi.json
#   ./scripts/openapi.sh --check                fail if docs/openapi.json differs from what the server generates
#   ./scripts/openapi.sh --check --host URL     the same against a running server (ctest uses its API test server)
# Never edit docs/openapi.json by hand: change the controller's documentation() or the DTO's schema() and run this.
set -euo pipefail
cd "$(dirname "$0")/.."

readonly OUTPUT="docs/openapi.json"
readonly PORT="5557" # not the port of a development server, api-test.sh or ctest
CHECK=false
HOST=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --check) CHECK=true; shift ;;
        --host) HOST="$2"; shift 2 ;;
        -h | --help) sed -n '2,6p' "$0"; exit 0 ;;
        *) echo "Unknown option: $1" >&2; exit 2 ;;
    esac
done

WORK_DIR="$(mktemp -d)"
cleanUp() {
    ./scripts/api-server.sh stop --dir "$WORK_DIR"
    rm -rf "$WORK_DIR"
}
trap cleanUp EXIT

if [[ -z "$HOST" ]]; then
    cmake --build --preset dev > /dev/null
    ./scripts/api-server.sh start --binary build/dev/tripsplit --port "$PORT" --dir "$WORK_DIR" > /dev/null
    HOST="http://localhost:$PORT"
fi

curl --silent --show-error --fail --output "$WORK_DIR/openapi.json" "$HOST/openapi.json"

if [[ "$CHECK" == true ]]; then
    if ! diff -u "$OUTPUT" "$WORK_DIR/openapi.json"; then
        echo "" >&2
        echo "❌ $OUTPUT is out of date: run ./scripts/openapi.sh and commit the result." >&2
        exit 1
    fi
    echo "✅ $OUTPUT is up to date."
    exit 0
fi

cp "$WORK_DIR/openapi.json" "$OUTPUT"
echo "✅ Wrote $OUTPUT"
