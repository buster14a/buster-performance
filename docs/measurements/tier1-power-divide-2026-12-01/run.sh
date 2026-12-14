#!/usr/bin/env bash
# On benchpress, with the pinned Clang on PATH and EXCLUSIVE_OWNER, EXCLUSIVE_TITLE and EXCLUSIVE_LINK set.
# bash run.sh /absolute/path/to/baseline/compiler /absolute/path/to/candidate/compiler TARGET OUTPUT_DIR
set -euo pipefail
before=$1
after=$2
target=$3
source_dir=$(cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$4"
cd -- "$4"
lock=$HOME/buster-fast-bench/exclusive.sh
run()
{
    "$lock" timeout -k 5 180 taskset -c 2 "$@"
}
for version in before after; do
    compiler=$before
    if [[ $version == after ]]; then compiler=$after; fi
    run "$compiler" --tier1 --tier1-strict --verify --tier1-report -march="$target" \
        -fno-asynchronous-unwind-tables -c "$source_dir/kernels.c" -o "$version.o" > "$version.compile" 2>&1
done
nm -g --defined-only before.o | awk '$2 == "T" { print $3, "baseline_" $3 }' > rename.txt
objcopy --redefine-syms=rename.txt before.o renamed.o
run clang -O2 -march=znver5 -DREFERENCE -c "$source_dir/kernels.c" -o reference.o
for layout in baseline-first candidate-first; do
    objects=(renamed.o after.o)
    if [[ $layout == candidate-first ]]; then objects=(after.o renamed.o); fi
    run clang -O2 -march=znver5 -Wall -Wextra -Werror -no-pie "$source_dir/bench.c" "${objects[@]}" reference.o -o "$layout"
done
{
    uname -srm
    awk -F ': ' '/model name/ {print $2; exit}' /proc/cpuinfo
    clang --version | head -1
    sha256sum "$before" "$after" before.o after.o baseline-first candidate-first
} > environment.txt
for layout in baseline-first candidate-first; do
    run bash -c '
        set -e
        context() {
            cat /proc/loadavg >&2
            ps -eo psr,pcpu,pid,etimes,comm --sort=-pcpu | head >&2
        }
        context
        "./$1" 11
        context
    ' bash "$layout" > "$layout.tsv" 2> "$layout.load"
done
