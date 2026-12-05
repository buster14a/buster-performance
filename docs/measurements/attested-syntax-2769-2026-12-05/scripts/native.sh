#!/usr/bin/env bash
# Run from the measurement directory on benchpress, with Release binaries in ARM/build.
set -euo pipefail
cd "$(dirname "$0")"
script=$PWD/${0##*/}
arm=$1
phase=$2
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
export LC_ALL=C
export EXCLUSIVE_OWNER=codex-2769 EXCLUSIVE_TITLE="Issue 2769: $arm $phase" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2769
if [[ ${BUSTER_9700X_HELD:-} != 1 ]]; then
    exec "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 140 bash "$script" "$@"
fi
if [[ $phase == pair ]]; then
    round=$3
    order=(base head)
    if ((round % 2 == 0)); then order=(head base); fi
    for variant in "${order[@]}"; do
        bash "$script" "$variant" stat "$round"
        bash "$script" "$variant" profile "$round"
    done
    exit 0
fi
results=verified
if [[ ${HEADERS:-pinned} == system ]]; then results=original; fi
mkdir -p "$results/$arm/memo"
dest=$PWD/$results/$arm
bin=$PWD/$arm/build/compiler
flags=(-std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite" --no-direct)
if [[ ${HEADERS:-pinned} == system ]]; then
    # The original issue's compile options use the benchmark host's default headers.
    flags=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite")
fi
args=("${flags[@]}" "--attested-memo=$dest/memo" -c "$corpus/sqlite/sqlite3.c" -o "$dest/measure.o")
snapshot() { date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; }
snapshot
case $phase in
prepare)
    lscpu | sed -n '/^Model name:/p'
    sha256sum "$bin" "$corpus/sqlite/sqlite3.c"
    cat /proc/sys/kernel/perf_event_max_sample_rate
    cat /sys/kernel/mm/transparent_hugepage/enabled
    perf --version
    printf 'compile arguments:'; printf ' %q' "${args[@]}"; printf '\n'
    if compgen -G "$dest/memo/*.attested" > /dev/null; then echo "prepare needs a fresh result directory" >&2; exit 1; fi
    for mode in cold warm off; do
        opt=--attested-memo=$dest/memo
        extra=()
        if [[ $mode == off ]]; then
            opt=--attested=off
            if [[ ${HEADERS:-pinned} == system ]]; then extra=("--attested-memo=$dest/memo"); fi
        fi
        taskset -c 2 setarch -R "$bin" "${flags[@]}" "${extra[@]}" "$opt" -c "$corpus/sqlite/sqlite3.c" -o "$dest/$mode.o" > "$dest/$mode.out" 2> "$dest/$mode.err"
    done
    for ext in o out err; do
        cmp "$dest/cold.$ext" "$dest/off.$ext"
        cmp "$dest/warm.$ext" "$dest/off.$ext"
    done
    BUSTER_DEBUG_ATTESTED=1 taskset -c 2 setarch -R "$bin" --time-stages "${args[@]}" > "$dest/stages.out" 2> "$dest/stages.err"
    sha256sum "$dest/"{cold,warm,off}.{o,err}
    if [[ ${HEADERS:-pinned} == system ]]; then
        taskset -c 2 setarch -R "$bin" measure-attested --passes 1 "${flags[@]}" -fsyntax-only "$corpus/sqlite/sqlite3.c" > "$dest/census.txt" 2> "$dest/census.err"
    fi
    ;;
profile)
    round=$3
    # A fixed event period makes the sampled IP counts proportional to user cycles.
    perf record -q --no-buildid-cache -e cycles:u -c 150000 -o "$dest/profile.data" -- taskset -c 2 setarch -R bash -c 'for i in {1..18}; do "$@" || exit; done' bash "$bin" "${args[@]}"
    perf script -i "$dest/profile.data" -F comm,ip,sym | awk '$1=="compiler" {n++; for(i=2;i<=NF;i++) if($i~/^(check_attested_|executable_hash_)/) {s=$i; sub(/\+.*/, "",s); hits[s]++; break}} END {if(!n || !length(hits)) exit 1; print "TOTAL", n; for(s in hits) print s,hits[s]}' | sort > "$dest/profile-$round.txt"
    cat "$dest/profile-$round.txt"
    ;;
stat)
    for mode in memo off; do
        opt=--attested-memo=$dest/memo
        extra=()
        if [[ $mode == off ]]; then
            opt=--attested=off
            if [[ ${HEADERS:-pinned} == system ]]; then extra=("--attested-memo=$dest/memo"); fi
        fi
        taskset -c 2 setarch -R perf stat -x, -o "$dest/$mode-$3.csv" -e cycles:u,instructions:u,page-faults -- "$bin" "${flags[@]}" "${extra[@]}" "$opt" -c "$corpus/sqlite/sqlite3.c" -o "$dest/measure.o"
    done
    ;;
esac
snapshot
