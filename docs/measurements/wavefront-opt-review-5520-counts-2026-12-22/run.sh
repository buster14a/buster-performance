#!/usr/bin/env bash
# Rebuilds every count in out/ from buster at bff2643 and compares it with what is committed here. Counts only: nothing is
# timed, so no 9700X lock. Needs a host with the AVX-512 set in host_isa.h, clang, git, patch and (to fetch inputs) zstd.
#
#   BUSTER=~/buster W=/tmp/counts ./run.sh
#
# BUSTER is any clone of buster14a/buster that has the commit; it is only read. INPUTS, if set, is a directory
# tools/ci/fetch-wavefront.sh already filled; otherwise that script fills $W/inputs.
set -euo pipefail
commit=bff26432e2cdd62d0bebcccbd75b203559647011
: "${BUSTER:?a clone of buster14a/buster}" "${W:?a new work directory}"
here=$(cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$W/bin" "$W/out" "$W/o"
W=$(cd -- "$W" && pwd)
inputs=${INPUTS:-$W/inputs}
[ -d "$inputs" ] || bash "$BUSTER/tools/ci/fetch-wavefront.sh" "$inputs"

# Two trees: `clean` for the drivers and the pinned dumps, `hook` with the measurement patch.
for tree in clean hook; do
    mkdir "$W/$tree"
    git -C "$BUSTER" archive "$commit" src tools | tar -xm -C "$W/$tree"
done
patch -s -p1 -d "$W/hook" < "$here/ir_census.patch"
cp "$here/ir_census.h" "$W/hook/src/buster/compiler/"

flags="-std=c17 -march=native -O2 -fno-strict-aliasing -Wno-unused-function"
static="-D_GNU_SOURCE -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
build() # TREE SOURCE OUTPUT [flags]
{
    local tree=$1 source=$2 output=$3
    shift 3
    # shellcheck disable=SC2086
    clang $flags "$@" "-I$W/$tree/src" "-I$W/$tree/tools/wavefront" "$source" -o "$W/bin/$output" -lm
}
builds=(
    "clean $W/clean/tools/wavefront/wf_opt_b1_test.c b1" "clean $W/clean/tools/wavefront/wf_opt_b2_test.c b2"
    "hook $W/hook/tools/wavefront/wf_opt_b1_test.c b1-hook" "hook $W/hook/tools/wavefront/wf_opt_b2_test.c b2-hook"
    "clean $W/clean/tools/wavefront/wf_cc.c buster-wf-cc $static" "clean $W/clean/tools/wavefront/wf_opt_cc.c buster-wf-opt $static"
    "clean $here/ir_counts.c ir_counts" "clean $here/op_map.c op_map" "clean $here/alloc_model.c alloc_model"
    "clean $here/print_mops.c print_mops"
)
for ((i = 0; i < ${#builds[@]}; i += 4)); do # four at a time
    pids=()
    for line in "${builds[@]:i:4}"; do
        # shellcheck disable=SC2086
        build $line &
        pids+=($!)
    done
    for pid in "${pids[@]}"; do wait "$pid"; done
done

b=$W/bin o=$W/out d=$W/o
sql=("$inputs/corpus/sqlite/sqlite3.c" -w "-I$inputs/corpus/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
lua=("$inputs/lua/src/lvm.c" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)

# The dumps, from the clean tool and from the patched one: they must be the pinned ones, and the same.
"$b/b1" --file "${sql[@]}" --dump-bin "$d/sqlite3.wfir" > /dev/null
"$b/b1" --file "${lua[@]}" --dump-bin "$d/lvm.wfir" > /dev/null
(cd "$d" && sha256sum --quiet -c "$here/dumps.sha256")
for name in sqlite3 lvm; do
    [ "$name" = sqlite3 ] && args=("${sql[@]}") || args=("${lua[@]}")
    echo "== $name.wfir"
    WF_VARDUMP=$d/$name.var WF_LEXDUMP=$d/$name.lex "$b/b1-hook" --file "${args[@]}" --dump-bin "$d/hook.wfir" 2>&1 > /dev/null |
        grep -E '^variable'
    cmp "$d/hook.wfir" "$d/$name.wfir"
done > "$o/variables.txt"

for name in sqlite3 lvm; do
    echo "== $name.wfir"
    [ "$name" = sqlite3 ] && fns=(sqlite3VdbeExec) || fns=(luaV_execute)
    "$b/ir_counts" "$d/$name.wfir" "${fns[@]}"
done > "$o/ir_counts.txt"
for name in sqlite3 lvm; do echo "== $name.wfir"; "$b/op_map" "$d/$name.wfir"; done > "$o/op_map.txt"
for name in sqlite3 lvm; do echo "== $name.wfir"; "$b/alloc_model" "$d/$name.wfir" "$d/$name.var"; done > "$o/alloc_model.txt"

# The real K-RA with B2's exact loop depth, then with the parser's. B2's own statistics keep the exact weights.
quality() { "$b/b2-hook" --dump "$1" --kernel all --verify | tail -1 | grep -oE '\b(w_mops|w_spills|w_edge)=[0-9]+' | paste -sd' '; }
for name in sqlite3 lvm; do
    echo "== $name.wfir"
    printf '%-40s' 'exact depth'; quality "$d/$name.wfir"
    printf '%-40s' 'parser depth, functions without labels'; WF_LEXIN=$d/$name.lex quality "$d/$name.wfir"
    printf '%-40s' 'parser depth, every function'; WF_LEXIN=$d/$name.lex WF_LEXALL=1 quality "$d/$name.wfir"
done > "$o/parser_depth.txt"

# Invalid C through both paths; what each tool said, as its exit status.
status() { local s=0; "$@" > "$d/log" 2>&1 || s=$?; echo "$s"; }
for n in 1 2 3 4; do
    c=$here/cases/$n.c
    printf '%s.c: clang %s, buster-wf-cc %s, ' "$n" "$(status clang -std=c17 -fsyntax-only "$c")" "$(status "$b/buster-wf-cc" -c "$c" -o "$d/x.o")"
    printf 'B1 %s ' "$(status "$b/b1" --file "$c" --dump-bin "$d/x.wfir")"
    printf '(%s), B2 --verify %s\n' "$(grep -oE 'verify_ok=[0-9]' "$d/log" | head -1)" "$(status "$b/b2" --dump "$d/x.wfir" --kernel all --verify)"
done > "$o/invalid_c.txt"
"$b/b1" --file "$here/cases/abi.c" --dump-bin "$d/abi.wfir" > /dev/null
"$b/print_mops" "$d/abi.wfir" > "$o/abi.txt"

# What the optimizing driver itself does.
{
    for level in 1 2; do
        printf -- '-O%s on sqlite3.c: ' "$level"
        "$b/buster-wf-opt" "-O$level" --opt-capture-stats -c "${sql[@]}" -o "$d/O$level.o" 2>&1 | grep -oE '\b(fns|fallback_fns)=[0-9]+' | paste -sd' '
    done
    cmp "$d/O1.o" "$d/O2.o" && echo "the -O1 and -O2 objects are byte-identical"
    printf 'int f(int x) { return x + 1; }\n' > "$d/one.c"
    "$b/buster-wf-opt" -O1 --opt-strict -c "$d/one.c" -o "$d/one.o" 2>&1 | grep -oE -- '--opt-strict.*' || true
    printf 'symbols of B1, SSA construction and B2 in buster-wf-opt: %s\n' "$(nm "$b/buster-wf-opt" | grep -cE ' [tT] wf_(b1|sink|b2|opt_ssa)_' || true)"
} > "$o/driver.txt"

diff -r "$here/out" "$o" && echo "every count matches the record"
