#!/usr/bin/env bash
# Run after run.sh in the same private directory. The sed command loads just the prologue and run_locked.
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
run_locked "$clang" -Wall -Wextra -Werror -O2 elapsed.c -o elapsed
work=$(mktemp -d /dev/shm/wf5299-XXXXXXXX)
trap 'cd "$root"; rm -rf -- "$work"' EXIT
for name in lua33 musl1336; do
    source "$root/workloads.sh"
    args=( "${args[@]/--preamble-stats/}" )
    inputs=()
    for arg in "${args[@]}"; do
        if [[ -n $arg ]]; then inputs+=("$arg"); fi
    done
    mkdir "$work/$name"
    cd "$work/$name"
    for round in {0..7}; do
        echo "run $name $round compile"
        run_locked "$root/elapsed" "$root/stock-cc" -c -w "${inputs[@]}"
        if [[ $round == 0 ]]; then
            diff -qr . "$root/out-$name-stock"
            wc -c ./*.o | tail -1
        fi
        archivers=(llvm-ar ar)
        if ((round % 2)); then archivers=(ar llvm-ar); fi
        for arch in "${archivers[@]}"; do
            echo "run $name $round $arch"
            run_locked "$root/elapsed" "/usr/bin/$arch" rcsD "$arch.a" *.o
            if [[ $round == 0 ]]; then
                wc -c "$arch.a"
                sha256sum "$arch.a"
                run_locked "/usr/bin/$arch" t "$arch.a" | wc -l
            fi
            unlink "$arch.a"
        done
        rm -- *.o
    done
done
