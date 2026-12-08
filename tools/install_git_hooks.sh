#!/usr/bin/env bash
set -euo pipefail

root="$(git rev-parse --show-toplevel)"
cd "$root"

chmod +x .githooks/pre-commit .githooks/post-commit .githooks/post-merge .githooks/run-full.sh
git config core.hooksPath .githooks

echo "ReSim git hooks installed from .githooks."
echo "Skip them for one command with: RESIM_SKIP_HOOKS=1 git commit ..."
