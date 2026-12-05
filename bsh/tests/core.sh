#!/usr/bin/env bash
# Build Core and Flecs alone on Linux and run every test they register.
set -euo pipefail
cd "$(dirname "$0")/../.."
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT
cc -std=gnu99 -Isrc -Iinc/flecs -Dzox_linux -Dzox_tests -Dzox_logs \
    bsh/tests/core.c inc/flecs/flecs.c -lm -pthread -o "$build_dir/core"

tests=$("$build_dir/core" --tst list | sed -n 's/.*\[tst\] test: //p')
[[ -n "$tests" ]]
while IFS= read -r name; do
    timeout 120 "$build_dir/core" --tst "$name"
done <<< "$tests"
