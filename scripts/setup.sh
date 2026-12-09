#!/bin/bash
# Prepares a fresh clone for development, in one go:
#   1. installs the Brewfile's tools that are missing (never upgrades what is already installed)
#   2. checks the clang-format version CI uses, and installs clang-tidy with pip
#   3. turns on the shared git hooks (scripts/hooks)
#   4. configures, builds and tests the dev preset
#   ./scripts/setup.sh
# Safe to run again at any time: every step skips what is already done.
set -euo pipefail
cd "$(dirname "$0")/.."

# The versions CI uses: formatting and static analysis change between major versions
readonly CLANG_FORMAT_MAJOR="23"
readonly CLANG_TIDY_VERSION="22.1.8" # also in .github/workflows/tests.yml and scripts/tidy.sh

step() { echo ""; echo "▶ $1"; }
warn() { echo "⚠️  $1" >&2; }

step "Tools (Brewfile)"
if ! command -v brew > /dev/null; then
    echo "❌ Homebrew not found: install it from https://brew.sh and run this script again." >&2
    echo "   On Windows, see the README (Windows)." >&2
    exit 1
fi
brew bundle install --file=Brewfile --no-upgrade

CLANG_FORMAT_FOUND="$(clang-format --version | sed -n 's/.*version \([0-9]*\).*/\1/p')"
if [[ "$CLANG_FORMAT_FOUND" != "$CLANG_FORMAT_MAJOR" ]]; then
    warn "clang-format $CLANG_FORMAT_FOUND found; CI uses $CLANG_FORMAT_MAJOR. Run: brew upgrade clang-format"
fi

step "clang-tidy $CLANG_TIDY_VERSION"
CLANG_TIDY="$(command -v clang-tidy || echo "$(python3 -m site --user-base)/bin/clang-tidy")"
if [[ -x "$CLANG_TIDY" ]] && "$CLANG_TIDY" --version | grep -q "version $CLANG_TIDY_VERSION"; then
    echo "Already installed: $CLANG_TIDY"
elif python3 -m pip install --user --quiet "clang-tidy==$CLANG_TIDY_VERSION"; then
    echo "Installed with pip in $(python3 -m site --user-base)/bin"
else
    # Not needed to build or test, so the setup goes on
    warn "could not install clang-tidy with pip. Try: pipx install clang-tidy==$CLANG_TIDY_VERSION"
fi

step "Git hooks"
if git rev-parse --git-dir > /dev/null 2>&1; then
    git config core.hooksPath scripts/hooks
    echo "pre-commit formats the staged C++ files; commit-msg checks Conventional Commits."
else
    warn "not a git repository: hooks not enabled"
fi

step "Build (dev preset)"
cmake --preset dev
cmake --build --preset dev

step "Unit and integration tests"
ctest --preset dev

echo ""
echo "✅ Ready. Next:"
echo "   ./build/dev/tripsplit       start the server on http://localhost:5555"
echo "   ./scripts/api-test.sh       run the API tests (hurl/) against a server of their own"
echo "   CONTRIBUTING.md             how to format, analyze and commit"
