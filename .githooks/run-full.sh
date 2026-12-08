#!/usr/bin/env bash
set -euo pipefail

root="$(git rev-parse --show-toplevel)"
cd "$root"

jobs="${RESIM_HOOK_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"
build_dir="out/build/hooks-release"

echo "[full] Release build + full CTest (includes EX1 + MOO)"
cmake -S . -B "$build_dir" \
    -DCMAKE_BUILD_TYPE=Release \
    -DRESIM_BUILD_TESTING=ON \
    -DRESIM_ENABLE_LONG_TESTS=ON >/dev/null
cmake --build "$build_dir" -j "$jobs"
ctest --test-dir "$build_dir" --output-on-failure -j "$jobs"
