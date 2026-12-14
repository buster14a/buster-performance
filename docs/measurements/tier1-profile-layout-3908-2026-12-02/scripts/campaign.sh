#!/usr/bin/env bash
# Run from the measurement workspace on benchpress.
set -euo pipefail

root=$(cd "$(dirname "$0")" && pwd)
cd "$root"
compiler=$root/compiler/build/compiler
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-3908 EXCLUSIVE_TITLE="Tier 1 profile layout" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3908
export LC_ALL=C

lua_files=(lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua)
lua_scripts=(calls tables strings arithmetic closures)
sqlite_flags=(--tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$root/inputs/sqlite" -I"$root/inputs/st")
lua_flags=(--tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
sqlite_run=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
sqlite_source=$root/inputs/st/speedtest1-unity.c
lua_source=$root/inputs/lua/lua-5.4.8/src
events=task-clock,cycles:u,instructions:u,branch-misses:u
mkdir -p evidence train exe

load() {
    printf '%s %s\n' "$(date -u +%FT%TZ)" "$*"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 || true
}

build_training() {
    cc -std=gnu17 -O2 -Wall -Wextra -Werror layout-samples.c -o train/layout-samples
    "$compiler" "${sqlite_flags[@]}" --tier1-layout-map=sqlite3VdbeExec -c "$sqlite_source" -o train/speedtest1.o 2> evidence/sqlite-map.txt
    "$compiler" "${sqlite_flags[@]}" --tier1-layout-map=yy_reduce -c "$sqlite_source" -o train/sqlite-parser-map.o 2> evidence/sqlite-parser-map.txt
    cmp train/speedtest1.o train/sqlite-parser-map.o
    cc -no-pie -Wl,--no-relax -o train/speedtest1 train/speedtest1.o -lm
    local file map objects=()
    : > evidence/lua-map.txt
    for file in "${lua_files[@]}"; do
        map=()
        if [[ $file == lvm ]]; then map=(--tier1-layout-map=luaV_execute); fi
        "$compiler" "${lua_flags[@]}" "${map[@]}" -c "$lua_source/$file.c" -o "train/$file.o" 2>> evidence/lua-map.txt
        objects+=("train/$file.o")
    done
    cc -no-pie -Wl,--no-relax -o train/lua "${objects[@]}" -lm -ldl
    sha256sum train/speedtest1 train/lua > evidence/training-binaries.sha256
}

train_profiles() {
    local event=cycles:u period=100003
    taskset -c 2 perf record -e "$event" -c "$period" -o train/sqlite.perf -- train/speedtest1 --memdb --size 18 --testset main --verify > evidence/training-sqlite.txt
    taskset -c 2 perf record -e "$event" -c "$period" -o train/lua.perf -- train/lua train.lua > evidence/training-lua.txt
    perf script -i train/sqlite.perf -F ip > train/sqlite.ips
    perf script -i train/lua.perf -F ip > train/lua.ips
    printf 'buster-tier1-layout-v1 2\n' > evidence/layout.profile
    profile sqlite3VdbeExec speedtest1 evidence/sqlite-map.txt train/sqlite.ips 3 >> evidence/layout.profile
    profile luaV_execute lua evidence/lua-map.txt train/lua.ips 3 >> evidence/layout.profile
    # Inspect the parser's training coverage as an additional candidate.
    if ! profile yy_reduce speedtest1 evidence/sqlite-parser-map.txt train/sqlite.ips 3 > evidence/sqlite-parser.profile-row; then
        printf 'yy_reduce did not have a usable hot/cold split in this training run.\n' >&2
    fi
}

profile() {
    local name=$1 binary=$2 map=$3 ips=$4 minimum=$5 ip
    ip=$(nm -n "train/$binary" | awk -v symbol="$name" '$3 == symbol {print $1}')
    train/layout-samples "$map" "$ip" "$name" "$minimum" < "$ips"
}

build_variants() {
    mkdir -p base hot
    local variant file profile_flags=()
    for variant in base hot; do
        if [[ $variant == hot ]]; then profile_flags=(--tier1-layout-profile="$root/evidence/layout.profile"); fi
        "$compiler" "${sqlite_flags[@]}" "${profile_flags[@]}" -c "$sqlite_source" -o "$variant/speedtest1.o"
        for file in "${lua_files[@]}"; do
            if [[ $variant == hot && $file != lvm ]]; then
                cp "base/$file.o" "hot/$file.o"
            else
                "$compiler" "${lua_flags[@]}" "${profile_flags[@]}" -c "$lua_source/$file.c" -o "$variant/$file.o"
            fi
        done
    done
    cmp base/speedtest1.o train/speedtest1.o
    cmp base/lvm.o train/lvm.o
    if cmp -s base/speedtest1.o hot/speedtest1.o || cmp -s base/lvm.o hot/lvm.o; then
        echo 'A matching profile did not change the corresponding benchmark object.' >&2
        return 1
    fi
    sha256sum {base,hot}/*.o > evidence/objects.sha256
}

link_variants() {
    local layout variant file order=() objects=()
    : > evidence/orders.txt
    for layout in {0..32}; do
        order=("${lua_files[@]}")
        if (( layout != 0 )); then
            mapfile -t order < <(printf '%s\n' "${lua_files[@]}" | shuf --random-source=<(yes "$layout"))
        fi
        printf '%s %s\n' "$layout" "${order[*]}" >> evidence/orders.txt
        for variant in base hot; do
            objects=()
            for file in "${order[@]}"; do objects+=("$variant/$file.o"); done
            cc -no-pie -Wl,--no-relax -o "exe/lua-$variant-$layout" "${objects[@]}" -lm -ldl
        done
    done
    for layout in {0..31}; do
        # The padding object precedes the measured unit, exactly 528 bytes per step.
        printf '.text\n.space %s, 0x90\n.section .note.GNU-stack,"",@progbits\n' "$((layout * 528))" | as -o "train/pad-$layout.o"
        for variant in base hot; do
            cc -no-pie -Wl,--no-relax -o "exe/sqlite-$variant-$layout" "train/pad-$layout.o" "$variant/speedtest1.o" -lm
        done
    done
    sha256sum exe/* > evidence/executables.sha256
    for file in exe/*; do nm -S "$file" | awk -v file="$file" '$4 == "luaV_execute" || $4 == "sqlite3VdbeExec" { print file, $1, $2, $4 }'; done > evidence/addresses.txt
}

sqlite_once() {
    local binary=$1 mode=$2
    local area
    area=$(mktemp -d /dev/shm/st3908.XXXXXX)
    mkdir "$area/db" "$area/tmp"
    local status=0
    if [[ $mode == verify ]]; then
        (cd "$area/db" && SQLITE_TMPDIR=$area/tmp taskset -c 2 "$root/$binary" "${sqlite_run[@]}" --verify speedtest1.db) || status=$?
    else
        (cd "$area/db" && SQLITE_TMPDIR=$area/tmp taskset -c 2 perf stat -x, -e "$events" -o "$root/train/perf-stat.txt" -- "$root/$binary" "${sqlite_run[@]}" speedtest1.db > /dev/null) || status=$?
    fi
    rm -rf "$area"
    return "$status"
}

run_order() {
    local iteration=$1 layout=$2 index=$3
    variants=(base hot)
    if (( (iteration + layout + index) % 2 )); then variants=(hot base); fi
}

table_row() {
    local output=$1
    shift
    printf '%s' "$*" >> "$output"
    awk -F, '/^[0-9]/{ if ($5 + 0 < 99.9) bad = 1; printf " %s", $1; seen++ }
             END { printf "\n"; if (bad || seen != 4) exit 1 }' train/perf-stat.txt >> "$output"
}

round() {
    local program=$1 iteration=$2 first=$3 last=$4 layout i script variant file
    local output=evidence/runs.tsv
    local variants=()
    load "$program round $iteration $first-$last start"
    for (( layout=first; layout<=last; layout++ )); do
        if [[ $program == lua ]]; then
            i=0
            for script in "${lua_scripts[@]}"; do
                run_order "$iteration" "$layout" "$i"
                for variant in "${variants[@]}"; do
                    file="exe/lua-$variant-$layout"
                    if (( iteration == 0 )); then
                        taskset -c 2 "$file" "inputs/lua/$script.lua" > train/check.txt
                        cmp "$root/inputs/ref/$script-clang0.out" train/check.txt
                    else
                        taskset -c 2 perf stat -x, -e "$events" -o train/perf-stat.txt -- "$file" "inputs/lua/$script.lua" > /dev/null
                        table_row "$output" "$script" "$layout" "$iteration" "$variant"
                    fi
                done
                i=$((i + 1))
            done
        else
            run_order "$iteration" "$layout" 0
            for variant in "${variants[@]}"; do
                file="exe/sqlite-$variant-$layout"
                if (( iteration == 0 )); then
                    sqlite_once "$file" verify > train/check.txt
                    grep -Fxq 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' train/check.txt
                else
                    sqlite_once "$file" measure
                    table_row "$output" sqlite "$layout" "$iteration" "$variant"
                fi
            done
        fi
    done
    load "$program round $iteration $first-$last end"
}

compile_rounds() {
    local iteration program variant
    local variants=() flags=() profile_flags=()
    load "compile cost start"
    for program in sqlite lua; do
        local source=$sqlite_source
        flags=("${sqlite_flags[@]}")
        if [[ $program == lua ]]; then
            source=$lua_source/lvm.c
            flags=("${lua_flags[@]}")
        fi
        for iteration in {0..15}; do
            run_order "$iteration" 0 0
            for variant in "${variants[@]}"; do
                profile_flags=()
                if [[ $variant == hot ]]; then profile_flags=(--tier1-layout-profile="$root/evidence/layout.profile"); fi
                taskset -c 2 perf stat -x, -e "$events" -o train/perf-stat.txt -- "$compiler" "${flags[@]}" "${profile_flags[@]}" -c "$source" -o train/compile.o
                if (( iteration != 0 )); then table_row evidence/compile.tsv "$program" 0 "$iteration" "$variant"; fi
            done
        done
    done
    load "compile cost end"
}

locked() {
    local label=$1 limit=$2
    shift 2
    "$lock" timeout -k 5 "$limit" bash "$root/campaign.sh" internal "$@" >> "evidence/$label.log" 2>&1
}

case ${1:-} in
    prepare)
        [[ -d inputs ]] || cp -a "$HOME/buster-fast-bench/3910-claude/inputs" "$root/inputs"
        (cd inputs && sha256sum lua/*.lua ref/*.out lua/lua-5.4.8/src/*.c st/*.c sqlite/sqlite3.c) > evidence/inputs.sha256
        locked training-build 330 build_training
        locked training-run 150 train_profiles
        locked variant-build 330 build_variants
        locked link 120 link_variants
        ;;
    measure)
        : > evidence/runs.tsv
        for iteration in $(seq 0 "${2:-5}"); do
            locked "lua-$iteration-a" 180 round lua "$iteration" 0 16
            locked "lua-$iteration-b" 180 round lua "$iteration" 17 32
        done
        for iteration in $(seq 0 "${3:-9}"); do
            locked "sqlite-$iteration" 180 round sqlite "$iteration" 0 31
        done
        ;;
    cost) : > evidence/compile.tsv; locked compile 360 compile_rounds ;;
    internal)
        shift
        "$@"
        ;;
    *) exit 2 ;;
esac
