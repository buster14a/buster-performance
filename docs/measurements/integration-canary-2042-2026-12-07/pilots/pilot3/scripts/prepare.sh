#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Off-host preparation of buster#2042's canary bundles (a cloud x86-64 host, never the 9700X).
#   prepare.sh WORK CORPUS LUA_SRC ARITHMETIC_LUA SQLITE_QUERY_C OUTPUT
# WORK holds base/, candidate/ and slowdown/ worktrees with their unbaked znver5 placements in WORK/out/SIDE/ and
# portable (vector-target) builds of base and candidate in their trees' build/cmake/vector-g0/Release/compiler, which
# generate the programs and the expected outputs here: the znver5 executables cannot run on this CPU. The 9700X's
# preparation verifies that its baked znver5 compilers reproduce every product byte for byte.
set -euo pipefail
export LC_ALL=C TZ=UTC
work=$1 corpus=$2 lua_src=$3 arithmetic=$4 sqlite_query=$5 output=$(realpath -m -- "$6")
clang=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang
placements=(0 16 32 48 2048 2064 2080 2096)
units=(lua lvm lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm
       lundump lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit)
lua_flags=(--tier1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include"
    -isystem "$corpus/headers/usr/include")
sqlite_flags=(--target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include"
    -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION
    -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$corpus/sqlite"
    --predefines "$corpus/provenance/gnu17-pinned-predefines.txt")
hash() { sha256sum | cut -d' ' -f1; }
# The compile-latency sentinel's unit: lparser.c (Tier 1, about 13 ms a compile on the 9700X). The pilot's lstring.c
# (5 ms) had an A/A control spread of +-1.2% from where each copy of the executable lay in memory.
lua_unit=lparser
mkdir "$output"
records="$output/records"
mkdir "$records"
# Eight relative link orders of Lua's 33 objects: rotations by 4k, every odd one reversed.
for k in 0 1 2 3 4 5 6 7; do
    n=${#units[@]}
    order=()
    for ((i = 0; i < n; i++)); do order+=("${units[(i + 4 * k) % n]}"); done
    if ((k % 2)); then
        reversed=()
        for ((i = n - 1; i >= 0; i--)); do reversed+=("${order[i]}"); done
        order=("${reversed[@]}")
    fi
    printf 'o%s\t%s\n' "$k" "${order[*]}" >> "$records/lua-orders.tsv"
done
# The clang -O0 oracle of the Lua workload.
mkdir "$output/oracle"
for unit in "${units[@]}"; do
    "$clang" -O0 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$lua_src/$unit.c" -o "$output/oracle/$unit.o"
done
"$clang" --ld-path=/usr/bin/ld.bfd -no-pie -o "$output/oracle/lua" "${units[@]/#/$output/oracle/}" -lm -ldl 2>/dev/null ||
    (cd "$output/oracle" && "$clang" --ld-path=/usr/bin/ld.bfd -no-pie -o lua "${units[@]/%/.o}" -lm -ldl)
"$output/oracle/lua" "$arithmetic" > "$records/oracle-arithmetic.txt"
oracle_output=$(hash < "$records/oracle-arithmetic.txt")
# The controlled program slowdown: a harness object, the same for every layout, linked last.
"$clang" -O2 -c "$work/slowdown/tools/performance/canary_delay.c" -o "$output/canary_delay.o"
for side in base candidate slowdown; do
    generator=$work/$side/build/cmake/vector-g0/Release/compiler
    [[ "$side" == slowdown ]] && generator=$work/base/build/cmake/vector-g0/Release/compiler
    bundle="$output/bundle/$side"
    mkdir -p "$bundle/placements" "$bundle/lua" "$bundle/objects"
    for p in "${placements[@]}"; do cp -- "$work/out/$side/compiler-$p" "$bundle/placements/compiler-$p"; done
    # Each input is compiled from its own directory and named relatively, as the 9700X's trials name it: an object
    # records its source path as given.
    for unit in "${units[@]}"; do
        (cd -- "$lua_src" && "$generator" "${lua_flags[@]}" --tier1-report -c -o "$bundle/objects/$unit.o" "$unit.c") > "$bundle/objects/$unit.report" 2>&1
    done
    while IFS=$'\t' read -r name list; do
        read -r -a order <<< "$list"
        objects=("${order[@]/#/$bundle/objects/}")
        objects=("${objects[@]/%/.o}")
        if [[ "$side" == slowdown ]]; then objects+=("$output/canary_delay.o"); fi
        "$clang" --ld-path=/usr/bin/ld.bfd -no-pie -o "$bundle/lua/lua-$name" "${objects[@]}" -lm -ldl
        got=$("$bundle/lua/lua-$name" "$arithmetic" | hash)
        [[ "$got" == "$oracle_output" ]] || { echo "lua $side $name differs from the oracle" >&2; exit 1; }
    done < "$records/lua-orders.tsv"
    if [[ "$side" == slowdown ]]; then cp "$output/canary_delay.o" "$bundle/objects/"; fi
    # Expected products: SQLite's object (checked by linking and querying it), Lua's unit object, Lua's output.
    (cd -- "$corpus/sqlite" && "$generator" --lanes 1 "${sqlite_flags[@]}" -c -o "$bundle/sqlite3.o" sqlite3.c)
    "$clang" -I "$corpus/sqlite" "$sqlite_query" "$bundle/sqlite3.o" -lm -o "$output/sqlite-query-$side" &&
        "$output/sqlite-query-$side" && echo "sqlite query passed ($side)" >> "$records/oracles.txt" ||
        echo "sqlite query not run here ($side): checked on the 9700X" >> "$records/oracles.txt"
    (cd -- "$lua_src" && "$generator" --lanes 1 "${lua_flags[@]}" -c -o "$output/unit-$side.o" "$lua_unit.c")
    cmp "$output/unit-$side.o" "$bundle/objects/$lua_unit.o"
    {
        printf 'sqlite-object\t%s\t%s\n' "$side" "$(hash < "$bundle/sqlite3.o")"
        printf 'lua-unit-object\t%s\t%s\n' "$side" "$(hash < "$bundle/objects/$lua_unit.o")"
        printf 'lua-arithmetic\t%s\t%s\n' "$side" "$oracle_output"
    } >> "$output/expected.tsv"
    (cd "$bundle" && find . -type f -print0 | sort -z | xargs -0 sha256sum) > "$output/bundle-$side.sha256"
    printf '%s\tbundle_sha256\t%s\n' "$side" "$(hash < "$output/bundle-$side.sha256")" >> "$output/sides.tsv"
    printf '%s\tsource\t%s\n%s\ttree\t%s\n' "$side" "$(git -C "$work/$side" rev-parse HEAD)" "$side" "$(git -C "$work/$side" rev-parse 'HEAD^{tree}')" >> "$output/sides.tsv"
done
{
    "$clang" --version
    sha256sum "$clang" /usr/bin/ld.bfd
    ld.bfd --version | sed -n 1p
    ldd --version | sed -n 1p
    cat "$(dirname "$clang")/../../hosted-tools.lock"
} > "$records/toolchain.txt"
