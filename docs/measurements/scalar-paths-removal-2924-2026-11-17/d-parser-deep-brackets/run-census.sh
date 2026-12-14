#!/bin/bash
set -euo pipefail
bench_dir=$(cd -- "$(dirname -- "$0")" && pwd)
base=$1
: "${base:?}"
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-3442 EXCLUSIVE_TITLE='Count K1 deep blocks in production parser'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3442
if [[ ! -d $bench_dir/source/.git ]]; then
    GIT_TERMINAL_PROMPT=0 git init "$bench_dir/source"
    GIT_TERMINAL_PROMPT=0 git -C "$bench_dir/source" fetch --depth 1 https://github.com/buster14a/buster.git "$base"
    git -C "$bench_dir/source" switch --detach FETCH_HEAD
fi
cd "$bench_dir/source"
test "$(git rev-parse HEAD)" = "$base"
git apply "$bench_dir/census.patch"
"$lock" timeout -k 15 600 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --jobs 8 > "$bench_dir/census-build.log" 2>&1
cp build/compiler build/compiler-census
git apply -R "$bench_dir/census.patch"
mkdir -p "$bench_dir/census"
cd "$bench_dir/census"
root=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
musl=$root/libc/musl
lua=$HOME/buster-fast-bench/2924-c-df-claude/c3pr/inputs/lua-5.4.8/src
for corpus in lua sqlite musl deep; do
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
        deep)
            python3 -c 'print("int deep(void) { return " + "(" * 176 + "1" + ")" * 176 + "; }")' > deep.c
            args=(deep.c)
            ;;
    esac
    "$lock" timeout -k 5 180 taskset -c 2 "$bench_dir/source/build/compiler-census" --tier1 -c --lanes 1 "${args[@]}" > "$corpus.stdout" 2> "$corpus.stderr"
    awk '/^K1 tokens / {calls++; tokens+=$3; packets+=$5} /^K1 deep block / {deep++; lanes+=$10} END {printf "%s: calls=%d tokens=%d packets=%d deep=%d outside_lanes=%d\n", name,calls,tokens,packets,deep,lanes}' name="$corpus" "$corpus.stderr"
    find . -maxdepth 1 -name '*.o' -type f -delete
done
