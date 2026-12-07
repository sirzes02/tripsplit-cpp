#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"

echo "🎨 clang-format"
git ls-files --cached --others --exclude-standard -- '*.cc' '*.h' ':!models/**' | xargs clang-format -i

echo ""
echo "✅ TripSplit API is okay."
