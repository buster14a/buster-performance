# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# The frozen sentinel suite of buster#2042's native canary study, sourced by scripts/trial.sh. $root is the
# experiment directory on benchpress; frozen/*.tsv hold the identities fixed before the first trial.
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
measure_cpu=2
# A capture is contaminated when the other online CPUs averaged this many busy CPUs or more while it ran.
foreign_limit=0.25
capture_timeout=60s
slowdown_ppm=30000
sentinels=(sqlite-object lua-unit-object lua-arithmetic)
placements=(0 16 32 48 2048 2064 2080 2096)
orders=(o0 o1 o2 o3 o4 o5 o6 o7)
experiment_sha256=$(cat "$root/frozen/experiment.sha256")
frozen_host=$(cat "$root/frozen/host-identity")
collector="$root/trees/base/build/placements/compiler-0"
frozen_field() { awk -F '\t' -v a="$1" -v b="$2" '$1 == a && $2 == b {print $3; found = 1} END {exit !found}' "$root/frozen/$3"; }
collector_source=$(frozen_field base source sides.tsv)
side_source() { frozen_field "$1" source sides.tsv; }
side_tree() { frozen_field "$1" tree sides.tsv; }
side_bundle() { frozen_field "$1" bundle_sha256 sides.tsv; }
identity() { frozen_field "$1" "$2" identities.tsv; }
plan_path() { printf '%s/frozen/plans/%s.json\n' "$root" "$1"; }
sqlite_flags=(--target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include"
    -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION
    -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$corpus/sqlite"
    --predefines "$corpus/provenance/gnu17-pinned-predefines.txt")
lua_flags=(--tier1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include"
    -isystem "$corpus/headers/usr/include")
# The compile-latency sentinel's unit (Tier 1, about 13 ms a compile on the 9700X): the pilot's lstring.c (5 ms) had an
# A/A control spread of +-1.2% from where each copy of the executable lay in memory, lparser.c +-0.4%.
lua_unit=lparser
# The measured processes' environment. The exit helper's huge-page collapse of the executable's pages (#2873) stalls
# short compiles in direct compaction on this host (THP always, fragmented memory): the pilot's 15-round A/A runs of
# the Lua unit had p90 3.6 times the median and 771 compaction stalls in 3.5 s, and none without it. The canary
# therefore excludes the helper's cost and benefit (a stated limitation) rather than measure that noise.
measure_env=(BUSTER_EXIT_HELPER=0)
sentinel_setup()
{
    # Two copies of each executable per layout average their pages' placement, which the pilot found to be most of
    # a layout's A/A spread; rounds bring each sentinel's capture to a few seconds.
    copies=2
    warmups=1
    case "$1" in
        sqlite-object) rounds=11; layouts=("${placements[@]}") ;;
        lua-unit-object) rounds=15; layouts=("${placements[@]}") ;;
        lua-arithmetic) rounds=5; layouts=("${orders[@]}") ;;
    esac
}
executable()
{
    case "$1" in
        lua-arithmetic) printf '%s/lua/%s/lua-%s\n' "$root" "$2" "$3" ;;
        *) printf '%s/trees/%s/build/placements/compiler-%s\n' "$root" "$2" "$3" ;;
    esac
}
# The compilers run on the measurement CPU by affinity (taskset), without --lane-cpus: pinning lanes takes the driver
# off its default tape path (c_checker_driver.c's tape_command), a different pipeline with a different object.
# Every sentinel runs in its input's directory and names the input relatively: an object records its source path as
# given (its STT_FILE symbol), and the off-host preparation compiled the same relative paths.
sentinel_directory()
{
    case "$1" in
        sqlite-object) printf '%s\n' "$corpus/sqlite" ;;
        lua-unit-object) printf '%s\n' "$root/inputs/lua-5.4.8/src" ;;
        lua-arithmetic) printf '%s\n' "$root/inputs" ;;
    esac
}
sentinel_arguments()
{
    case "$1" in
        sqlite-object) arguments=(--lanes 1 "${sqlite_flags[@]}" -c -o "$2/product.o" sqlite3.c) ;;
        lua-unit-object) arguments=(--lanes 1 "${lua_flags[@]}" -c -o "$2/product.o" "$lua_unit.c") ;;
        lua-arithmetic) arguments=(arithmetic.lua) ;;
    esac
}
# Runs one executable once and compares its product with the frozen expected digest of its side.
check_output()
{
    local sentinel=$1 side=$2 layout=$3 directory=$4 product expected
    rm -rf -- "$directory"
    mkdir -p -- "$directory"
    sentinel_arguments "$sentinel" "$directory"
    if [[ "$sentinel" == lua-arithmetic ]]; then
        (cd -- "$(sentinel_directory "$sentinel")" && env "${measure_env[@]}" taskset -c "$measure_cpu" "$(executable "$sentinel" "$side" "$layout")" "${arguments[@]}") > "$directory/product.o" || return 1
    else
        (cd -- "$(sentinel_directory "$sentinel")" && env "${measure_env[@]}" taskset -c "$measure_cpu" "$(executable "$sentinel" "$side" "$layout")" "${arguments[@]}") || return 1
    fi
    product=$(sha256sum < "$directory/product.o" | cut -d' ' -f1)
    expected=$(frozen_field "$sentinel" "$side" expected.tsv)
    printf '%s\t%s\t%s\t%s\n' "$sentinel" "$side" "$layout" "$product"
    rm -rf -- "$directory"
    [[ "$product" == "$expected" ]]
}
