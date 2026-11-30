#!/usr/bin/env bash
# Local probe-signal experiment only: this is not a compiler or queue timing.
set -euo pipefail
probe_output_dir=$(cd -- "$(dirname -- "$0")" && pwd)
probe_repo=$(git rev-parse --show-toplevel)
probe_cpu=$(taskset -pc $$ | sed 's/.*: //; s/[-,].*//')
probe_busy=()
probe_cleanup()
{
    for probe_pid in "${probe_busy[@]}"; do kill "$probe_pid" 2>/dev/null || true; done
    for probe_pid in "${probe_busy[@]}"; do wait "$probe_pid" 2>/dev/null || true; done
    probe_busy=()
}
trap probe_cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
cd -- "$probe_repo"
cc -std=c17 -O2 -Wall -Wextra -Werror -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni tools/ci/vector-probe.c -o "$probe_output_dir/vector-probe"
cc --version > "$probe_output_dir/compiler-version.txt"
printf 'cpu\t%s\n' "$probe_cpu" > "$probe_output_dir/contention-context.tsv"
sed -n '/^model name[[:space:]]*:[[:space:]]*/{s//model\t/p;q}' /proc/cpuinfo >> "$probe_output_dir/contention-context.tsv"
git rev-parse HEAD > "$probe_output_dir/base-revision.txt"
git diff -- tools/ci/vector-probe.c > "$probe_output_dir/probe.patch"
for probe_run in 1 2 3; do
    timeout --kill-after=1s 3s taskset -c "$probe_cpu" "$probe_output_dir/vector-probe" --speed > "$probe_output_dir/idle-$probe_run.tsv" 2> "$probe_output_dir/idle-$probe_run.stderr"
done
# The workers share the exact same logical CPU with the probe. Each also ends itself after five seconds if the
# parent disappears; the EXIT trap normally stops both immediately after the three measured runs.
for probe_worker in 1 2; do
    taskset -c "$probe_cpu" bash -c 'while (( SECONDS < 5 )); do :; done' &
    probe_busy+=("$!")
done
for probe_run in 1 2 3; do
    timeout --kill-after=1s 3s taskset -c "$probe_cpu" "$probe_output_dir/vector-probe" --speed > "$probe_output_dir/contended-$probe_run.tsv" 2> "$probe_output_dir/contended-$probe_run.stderr"
done
probe_cleanup
awk '$1 == "speed_ns" { print FILENAME, $2 }' "$probe_output_dir"/idle-*.tsv "$probe_output_dir"/contended-*.tsv
