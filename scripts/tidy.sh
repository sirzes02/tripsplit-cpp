#!/bin/bash
# Static analysis with clang-tidy (.clang-tidy, test/.clang-tidy) on the project's own .cc files. Every finding is an
# error, as in CI.
#   ./scripts/tidy.sh             every file
#   ./scripts/tidy.sh FILE...     only these files
# Needs compile_commands.json from `cmake --preset dev` and clang-tidy 22 (README, "Static analysis").
set -euo pipefail
cd "$(dirname "$0")/.."

readonly BUILD_DIR="build/dev"
readonly EXPECTED_MAJOR="22"

CLANG_TIDY="${CLANG_TIDY:-clang-tidy}"
if ! command -v "$CLANG_TIDY" > /dev/null; then
    # Installed with `pip3 install --user clang-tidy==...`: its folder is often not in PATH
    CLANG_TIDY="$(python3 -m site --user-base)/bin/clang-tidy"
fi
if ! command -v "$CLANG_TIDY" > /dev/null; then
    echo "❌ clang-tidy not found: pip3 install --user clang-tidy==22.1.8" >&2
    exit 1
fi

VERSION="$("$CLANG_TIDY" --version | sed -n 's/.*LLVM version \([0-9]*\).*/\1/p')"
if [[ "$VERSION" != "$EXPECTED_MAJOR" ]]; then
    echo "⚠️  clang-tidy $VERSION found; CI uses $EXPECTED_MAJOR, so the findings may differ." >&2
fi

if [[ ! -f "$BUILD_DIR/compile_commands.json" ]]; then
    echo "❌ $BUILD_DIR/compile_commands.json not found: run cmake --preset dev first" >&2
    exit 1
fi

# On macOS, clang-tidy needs the SDK to find the standard headers Apple clang finds by itself
EXTRA_ARGS=()
if [[ "$(uname)" == "Darwin" ]]; then
    EXTRA_ARGS+=("--extra-arg=-isysroot$(xcrun --show-sdk-path)")
fi

if [[ $# -gt 0 ]]; then
    FILES=("$@")
else
    FILES=()
    while IFS= read -r file; do
        FILES+=("$file")
    done < <(git ls-files --cached --others --exclude-standard -- '*.cc' ':!models/**')
fi

JOBS="$(getconf _NPROCESSORS_ONLN)"

echo "🔍 clang-tidy $VERSION on ${#FILES[@]} files ($JOBS at a time)"
printf '%s\n' "${FILES[@]}" |
    xargs -P "$JOBS" -n 1 "$CLANG_TIDY" -p "$BUILD_DIR" --quiet ${EXTRA_ARGS[@]+"${EXTRA_ARGS[@]}"}
echo "✅ clang-tidy found nothing."
