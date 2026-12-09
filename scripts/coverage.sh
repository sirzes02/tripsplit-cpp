#!/bin/bash
# Builds with coverage instrumentation and reports which lines of src/ the tests execute:
#   1. the unit and integration tests (build/coverage/test/tripsplit_test)
#   2. the API tests (hurl/), run by scripts/api-test.sh against the instrumented server
#   ./scripts/coverage.sh
# Prints a summary per file and writes an HTML report to build/coverage/coverage/index.html.
# Fails if the line coverage of src/ is below MIN_LINE_COVERAGE (override with TRIPSPLIT_MIN_LINE_COVERAGE=NN).
set -euo pipefail
cd "$(dirname "$0")/.."

BUILD_DIR=build/coverage # binaryDir of the coverage preset (CMakePresets.json)
TEST_BINARY="$BUILD_DIR/test/tripsplit_test"
SERVER_BINARY="$BUILD_DIR/tripsplit"
PROFILE_DATA="$BUILD_DIR/coverage.profdata"
# Raise it when coverage goes up, so it cannot silently drop back; never lower it to make a change pass
MIN_LINE_COVERAGE="${TRIPSPLIT_MIN_LINE_COVERAGE:-80}"
SERVER_PORT=5599 # not the port of a development server or of ./scripts/api-test.sh
# Only the project's own code counts: not tests, generated ORM models or system and Homebrew headers
IGNORE_REGEX='(/test/|/models/|/build/|^/opt/|^/usr/|^/Library/|^/Applications/)'

# On macOS the LLVM tools that match Apple Clang live behind xcrun
llvm() {
    if command -v xcrun >/dev/null 2>&1; then
        xcrun "$@"
    else
        "$@"
    fi
}

cmake --preset coverage
cmake --build --preset coverage
rm -f "$BUILD_DIR"/*.profraw "$PROFILE_DATA"

echo "🧪 Unit and integration tests"
LLVM_PROFILE_FILE="$BUILD_DIR/tests.profraw" "$TEST_BINARY"

echo "🌐 API tests"
# api-test.sh stops the server with SIGTERM, so it exits normally and writes its profile
LLVM_PROFILE_FILE="$BUILD_DIR/server.profraw" TRIPSPLIT_LOG_LEVEL=WARN \
    ./scripts/api-test.sh --preset coverage --port "$SERVER_PORT"

echo "📊 Coverage"
llvm llvm-profdata merge -sparse "$BUILD_DIR"/*.profraw -o "$PROFILE_DATA"
REPORT="$(llvm llvm-cov report "$TEST_BINARY" -object "$SERVER_BINARY" -instr-profile="$PROFILE_DATA" \
    -ignore-filename-regex="$IGNORE_REGEX")"
echo "$REPORT"
llvm llvm-cov show "$TEST_BINARY" -object "$SERVER_BINARY" -instr-profile="$PROFILE_DATA" \
    -ignore-filename-regex="$IGNORE_REGEX" -format=html -output-dir="$BUILD_DIR/coverage" -show-line-counts-or-regions

echo ""
echo "📊 HTML report: $BUILD_DIR/coverage/index.html"

# TOTAL row: the percentages are regions, functions, lines and branches, in that order; lines is the third
LINE_COVERAGE="$(echo "$REPORT" | awk '/^TOTAL/ {
    n = 0
    for (i = 2; i <= NF; i++) if ($i ~ /%$/ && ++n == 3) { sub(/%$/, "", $i); print $i }
}')"

if [ -z "$LINE_COVERAGE" ]; then
    echo "❌ Could not read the line coverage from the report"
    exit 1
fi

if awk -v actual="$LINE_COVERAGE" -v min="$MIN_LINE_COVERAGE" 'BEGIN { exit !(actual < min) }'; then
    echo "❌ Line coverage ${LINE_COVERAGE}% is below the minimum of ${MIN_LINE_COVERAGE}%"
    exit 1
fi

echo "✅ Line coverage ${LINE_COVERAGE}% (minimum ${MIN_LINE_COVERAGE}%)"
