#!/bin/bash
# Runs the API tests (hurl/) against a server of their own: it builds the preset, starts the server on a free port with
# an empty temporary database, runs hurl and stops the server, which leaves nothing behind.
#   ./scripts/api-test.sh                                 every .hurl file, with the dev preset
#   ./scripts/api-test.sh hurl/trips/crud.hurl            only these files
#   ./scripts/api-test.sh --preset sanitize --port 5599   another preset (CI) or port
# The server inherits the environment, so TRIPSPLIT_LOG_LEVEL=WARN or LLVM_PROFILE_FILE (coverage.sh) reach it.
set -euo pipefail
cd "$(dirname "$0")/.."

PRESET="dev"
PORT="5556" # not 5555, so it runs next to a development server
FILES=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --preset) PRESET="$2"; shift 2 ;;
        --port) PORT="$2"; shift 2 ;;
        -h | --help) sed -n '2,7p' "$0"; exit 0 ;;
        *) FILES+=("$1"); shift ;;
    esac
done

readonly BUILD_DIR="build/$PRESET" # binaryDir of every preset (CMakePresets.json)
readonly HOST="http://localhost:$PORT"

if [[ ! -f "$BUILD_DIR/build.ninja" ]]; then
    cmake --preset "$PRESET"
fi
cmake --build --preset "$PRESET"

# curl only fails to connect when nothing listens there
if curl --silent --output /dev/null --max-time 2 "$HOST/"; then
    echo "❌ Something already listens on port $PORT: stop it or pass --port" >&2
    exit 1
fi

WORK_DIR="$(mktemp -d)"
SERVER_LOG="$WORK_DIR/server.log"
SERVER_PID=""

stopServer() {
    if [[ -n "$SERVER_PID" ]]; then
        # SIGTERM makes Drogon quit cleanly (coverage profiles are only written on a normal exit)
        kill -TERM "$SERVER_PID" 2> /dev/null || true
        wait "$SERVER_PID" 2> /dev/null || true
        SERVER_PID=""
    fi
}
cleanUp() {
    stopServer
    rm -rf "$WORK_DIR"
}
trap cleanUp EXIT

TRIPSPLIT_PORT="$PORT" TRIPSPLIT_DB_PATH="$WORK_DIR/api-test.db" "$BUILD_DIR/tripsplit" > "$SERVER_LOG" 2>&1 &
SERVER_PID=$!

for attempt in $(seq 1 30); do
    if curl --silent --fail --output /dev/null "$HOST/health/ready"; then
        break
    fi
    if ! kill -0 "$SERVER_PID" 2> /dev/null || [[ "$attempt" == 30 ]]; then
        echo "❌ The server did not start. Its log:" >&2
        cat "$SERVER_LOG" >&2
        exit 1
    fi
    sleep 1
done

if [[ ${#FILES[@]} -eq 0 ]]; then
    HURL_FILES=(--glob "hurl/**/*.hurl")
else
    HURL_FILES=("${FILES[@]}")
fi

if ! hurl --test --variables-file hurl/local.env --variable host="$HOST" "${HURL_FILES[@]}"; then
    stopServer
    echo "" >&2
    echo "❌ API tests failed. Server log:" >&2
    cat "$SERVER_LOG" >&2
    exit 1
fi

stopServer
echo "✅ API tests passed."
