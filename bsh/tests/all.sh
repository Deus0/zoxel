#!/usr/bin/env bash
# Build once and run the eight native CI shards in parallel.
set -euo pipefail
cd "$(dirname "$0")/../.."

results_dir="${zox_tst_dir:-tst}"
mkdir -p "$results_dir"
export zox_tst_out="${zox_tst_out:-tst_$(basename "$results_dir")}"
# Share the host's CPUs across the games and their software renderers.
cores=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 8)
workers=$((cores / 8))
export zox_cores="${zox_cores:-$((workers > 1 ? workers : 1))}"
export LP_NUM_THREADS="${LP_NUM_THREADS:-1}"
# Each shard runs from the same binary, with separate logs and fixture files.
zox_tst_dir="$results_dir" bash bsh/tst.sh list "$@" > "$results_dir/discovery.log" || {
    echo "Test discovery failed. See $results_dir/discovery.log" >&2
    exit 1
}

pids=()
for shard in {1..8}; do
    shard_dir="$results_dir/shard_$shard"
    mkdir -p "$shard_dir"
    results="$results_dir/results_${shard}.tsv"
    : > "$results"
    # A game host searches eight consecutive ports (zox_net_host_ports).
    port=$(( ${zox_tst_net_port:-23460} + (shard - 1) * 8 ))
    echo "Starting shard $shard/8 ($shard_dir/run.log)"
    zox_tst_dir="$shard_dir" zox_tst_results="$results" zox_tst_net_port="$port" \
        bash bsh/tst.sh all --nobuild --shard "$shard/8" --skip lint_builds "$@" --net-port "$port" \
        > "$shard_dir/run.log" 2>&1 &
    pids+=("$!")
done

failed=()
for index in "${!pids[@]}"; do
    if ! wait "${pids[index]}"; then
        failed+=("$((index + 1))/8")
    fi
done
if (( ${#failed[@]} )); then
    echo "Failed shards: ${failed[*]}" >&2
    exit 1
fi
echo "All eight shards passed."
