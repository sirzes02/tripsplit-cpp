#!/bin/bash
# Runs the API tests (hurl/) against a server of their own: it builds the preset, starts the server on its own port with
# an empty temporary database (scripts/api-server.sh), runs hurl and stops the server, which leaves nothing behind. If a
# test fails, it prints the server log.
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
        -h | --help) sed -n '2,8p' "$0"; exit 0 ;;
        *) FILES+=("$1"); shift ;;
    esac
done

readonly BUILD_DIR="build/$PRESET" # binaryDir of every preset (CMakePresets.json)

if [[ ! -f "$BUILD_DIR/build.ninja" ]]; then
    cmake --preset "$PRESET"
fi
cmake --build --preset "$PRESET"

WORK_DIR="$(mktemp -d)"
cleanUp() {
    ./scripts/api-server.sh stop --dir "$WORK_DIR"
    rm -rf "$WORK_DIR"
}
trap cleanUp EXIT

./scripts/api-server.sh start --binary "$BUILD_DIR/tripsplit" --port "$PORT" --dir "$WORK_DIR"

if [[ ${#FILES[@]} -eq 0 ]]; then
    HURL_FILES=(--glob "hurl/**/*.hurl")
else
    HURL_FILES=("${FILES[@]}")
fi

if ! hurl --test --variables-file hurl/local.env --variable host="http://localhost:$PORT" "${HURL_FILES[@]}"; then
    ./scripts/api-server.sh stop --dir "$WORK_DIR"
    echo "" >&2
    echo "❌ API tests failed. Server log:" >&2
    cat "$WORK_DIR/server.log" >&2
    exit 1
fi

echo "✅ API tests passed."
