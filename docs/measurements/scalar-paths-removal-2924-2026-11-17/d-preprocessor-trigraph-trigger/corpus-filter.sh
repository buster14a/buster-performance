#!/bin/bash
set -euo pipefail
bench_dir=$(cd -- "$(dirname -- "$0")" && pwd)
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-3439 EXCLUSIVE_TITLE='Compare complete preprocessor runs after trigraph filtering'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3439
mkdir -p "$bench_dir/output-filter"
cd "$bench_dir/output-filter"
export LC_ALL=C
root=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
musl=$root/libc/musl
lua=$HOME/buster-fast-bench/2924-c-df-claude/c3pr/inputs/lua-5.4.8/src
for corpus in lua sqlite musl; do
    case "$corpus" in
        lua) args=("$lua"/*.c) ;;
        sqlite) args=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$root/sqlite" "$root/sqlite/sqlite3.c") ;;
        musl)
            args=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$root/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$root/musl-generated/obj/include" -I "$musl/include")
            declare -A seen=()
            for input in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do
                filename=${input##*/}
                if [[ ! ${seen[$filename]:-} ]]; then seen[$filename]=1; args+=("$input"); fi
            done
            ;;
    esac

    for round in 1 2 3 4 5; do
        sides=(baseline candidate)
        if (( round % 2 == 0 )); then sides=(candidate baseline); fi
        for side in "${sides[@]}"; do
            out="$corpus-$round-$side"
            "$lock" timeout -k 5 120 taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o "$out.csv" -- "$bench_dir/source/build/compiler-$side" -E -P "${args[@]}" > "$out.pp" 2> "$out.stderr"
            sha256sum -- "$out.pp" | cut -d ' ' -f1 > "$out.sha"
        done
        for kind in pp stderr sha; do
            cmp "$corpus-$round-baseline.$kind" "$corpus-$round-candidate.$kind"
        done
        rm -- "$corpus-$round-baseline.pp" "$corpus-$round-candidate.pp"
    done
    printf '%s preprocessor bytes and diagnostics matched
' "$corpus"
done
