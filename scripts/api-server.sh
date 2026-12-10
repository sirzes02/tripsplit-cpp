#!/bin/bash
# Starts and stops a server for the API tests, with its own port and an empty database in a folder of its own:
#   ./scripts/api-server.sh start --binary build/dev/tripsplit --port 5556 --dir DIR
#   ./scripts/api-server.sh stop --dir DIR
# DIR keeps the database, server.log and server.pid; stop leaves the log there to read. Used by api-test.sh and by the
# CTest fixture that runs hurl/ (test/CMakeLists.txt). The server inherits the environment (TRIPSPLIT_LOG_LEVEL,
# ASAN_OPTIONS, LLVM_PROFILE_FILE...).
set -euo pipefail
cd "$(dirname "$0")/.." # the server reads config.json and db/migrations/ from the project folder

usage() {
    sed -n '2,4p' "$0" >&2
    exit 2
}

[[ $# -ge 1 ]] || usage
COMMAND="$1"
shift
BINARY=""
PORT=""
DIR=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --binary) BINARY="$2"; shift 2 ;;
        --port) PORT="$2"; shift 2 ;;
        --dir) DIR="$2"; shift 2 ;;
        *) usage ;;
    esac
done
[[ -n "$DIR" ]] || usage

readonly PID_FILE="$DIR/server.pid"
readonly SERVER_LOG="$DIR/server.log"

start() {
    [[ -n "$BINARY" && -n "$PORT" ]] || usage
    local host="http://localhost:$PORT"

    if [[ ! -x "$BINARY" ]]; then
        echo "❌ $BINARY not found: build it first" >&2
        exit 1
    fi
    # curl only fails to connect when nothing listens there
    if curl --silent --output /dev/null --max-time 2 "$host/"; then
        echo "❌ Something already listens on port $PORT. A server left by an earlier run stops with:" >&2
        echo "   ./scripts/api-server.sh stop --dir $DIR" >&2
        exit 1
    fi

    mkdir -p "$DIR"
    rm -f "$DIR"/api-test.db* "$SERVER_LOG" "$PID_FILE"

    # stdin and stdout away from the caller: CTest waits for its test's output to close, and the server outlives it
    TRIPSPLIT_PORT="$PORT" TRIPSPLIT_DB_PATH="$DIR/api-test.db" "$BINARY" < /dev/null > "$SERVER_LOG" 2>&1 &
    echo $! > "$PID_FILE"

    for attempt in $(seq 1 30); do
        if curl --silent --fail --output /dev/null "$host/health/ready"; then
            echo "✅ Server on $host (log: $SERVER_LOG)"
            return
        fi
        if ! kill -0 "$(cat "$PID_FILE")" 2> /dev/null || [[ "$attempt" == 30 ]]; then
            echo "❌ The server did not start. Its log:" >&2
            cat "$SERVER_LOG" >&2
            stop
            exit 1
        fi
        sleep 1
    done
}

stop() {
    [[ -f "$PID_FILE" ]] || return 0
    local pid
    pid="$(cat "$PID_FILE")"
    rm -f "$PID_FILE"

    # SIGTERM makes Drogon quit cleanly (coverage profiles are only written on a normal exit). The server is not a
    # child of this script, so wait by polling until it is gone.
    kill -TERM "$pid" 2> /dev/null || return 0
    for attempt in $(seq 1 50); do
        kill -0 "$pid" 2> /dev/null || return 0
        sleep 0.2
    done
    echo "⚠️  The server did not stop in 10 s: killing it" >&2
    kill -KILL "$pid" 2> /dev/null || true
}

case "$COMMAND" in
    start) start ;;
    stop) stop ;;
    *) usage ;;
esac
