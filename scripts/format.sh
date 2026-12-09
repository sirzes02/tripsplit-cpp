#!/bin/bash
# Formats the project's C++ files with clang-format.
#   ./scripts/format.sh           format the files in place
#   ./scripts/format.sh --check   only report unformatted files and fail if there are any (used by CI)
set -euo pipefail
cd "$(dirname "$0")/.."

files() {
    git ls-files --cached --others --exclude-standard -- '*.cc' '*.h' ':!models/**'
}

if [[ "${1:-}" == "--check" ]]; then
    echo "🔍 clang-format (check)"
    files | xargs clang-format --dry-run --Werror
    echo "✅ Formatting is okay."
    exit 0
fi

echo "🎨 clang-format"
files | xargs clang-format -i

echo ""
echo "✅ Files formatted."
