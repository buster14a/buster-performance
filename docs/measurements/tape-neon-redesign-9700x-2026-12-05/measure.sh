#!/usr/bin/env bash
# Run on benchpress: measure.sh WORK COMPILER_DIR FROZEN_RAD SQLITE_DIR FIXTURE_DIR [PAIRS]
# COMPILER_DIR contains compiler-base and compiler-neon. WORK must not contain a prior sweep.
# BUSTER_WALL_TIMER is the absolute path to the compiled wall.c for a separate, perf-free sweep.
# Off benchpress, set BUSTER_MEASURE_LOCK to a wrapper (or /usr/bin/env on an idle, dedicated host).
set -euo pipefail
export LC_ALL=C TZ=UTC
unset SOURCE_DATE_EPOCH BUSTER_NO_DIRECT BUSTER_TAPE BUSTER_TEST_TAPE_BAILS
cpu=${BUSTER_MEASURE_CPU:-2}

snapshot()
{
    printf '%s %s %s\n' "$unit/$round/$role" "$1" "$(date -u +%FT%T.%NZ)"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,11p'
}

if [[ ${1-} == --sample ]]; then
    shift
    work=$1 bin=$2 rad=$3 sqlite=$4 fixtures=$5 unit=$6 round=$7 role=$8
    compiler="$bin/compiler-$role"
    out="$work/working/$unit.o"
    case $unit in
        sqlite)
            cd "$bin/.."
            args=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5
                  -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c") ;;
        assets)
            cd "$rad"
            args=(--tape -c -w raddbg-assets.c) ;;
        synthetic)
            cd "$fixtures"
            args=(--tape -c test-assets.c) ;;
        intrinsic)
            cd "$fixtures"
            args=(--tape -c -march=native test-intrin.c) ;;
        *)
            source "$rad/options.sh"
            cd "$rad/raddebugger/build"
            case $unit in
                metagen) source=${rad_units[0]} ;;
                server)  source=${rad_units[1]} ;;
                radbin)  source=${rad_units[2]} ;;
                radlink) source=${rad_units[3]} ;;
                raddbg)  source=${rad_units[4]} ;;
                *) exit 2 ;;
            esac
            args=("${rad_flags[@]}" "../src/$source.c") ;;
    esac
    if [[ $round == 0 ]]; then
        # Start each build's admission check without a pre-existing object.
        out="$work/working/$unit-$role.o"
        [[ ! -e $out ]]
        export BUSTER_TEST_TAPE_BAILS="$work/working/$unit-$role.bails"
        printf '%s\t%s\t%q\t' "$unit" "$role" "$PWD" >> "$work/commands.txt"
        printf '%q ' "$compiler" "${args[@]}" -o "$out" >> "$work/commands.txt"
        printf '\n' >> "$work/commands.txt"
    fi
    snapshot before >> "$work/host-snapshots.txt"
    status=0
    if [[ $round == 0 ]]; then
        taskset -c "$cpu" "$compiler" "${args[@]}" -o "$out" || status=$?
    elif [[ -n ${BUSTER_WALL_TIMER:-} ]]; then
        row=$(taskset -c "$cpu" "$BUSTER_WALL_TIMER" "$compiler" "${args[@]}" -o "$out") || status=$?
        if [[ $status == 0 ]]; then
            [[ $row =~ ^[1-9][0-9]*$'\t'[0-9]+$'\t'[0-9]+$ ]]
            printf '%s\t%s\t%s\t%s\n' "$unit" "$round" "$role" "$row" >> "$work/wall.tsv"
        fi
    else
        counters="$work/working/counters"
        taskset -c "$cpu" perf stat --no-big-num \
            -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults \
            -o "$counters" -- "$compiler" "${args[@]}" -o "$out" || status=$?
        if [[ $status == 0 ]]; then
            awk '$2=="seconds" && $3=="time" && $4=="elapsed" && $1>0 { elapsed=1 }
                 $2=="cycles:u" && $1>0 { cycles=1 }
                 END { exit !(elapsed && cycles) }' "$counters"
        fi
        printf 'sample;%s;%s;%s\n' "$unit" "$round" "$role" >> "$work/perf.txt"
        cat "$counters" >> "$work/perf.txt"
    fi
    snapshot after >> "$work/host-snapshots.txt"
    producer=none
    if [[ $status == 0 && -f $out ]]; then
        producer=$(readelf -p .comment "$out" | sed -n 's/^.*]  //p')
    fi
    printf '%s\t%s\t%s\t%s\t%s\n' "$unit" "$round" "$role" "$status" "$producer" >> "$work/routes.tsv"
    if [[ $round == 0 && $status == 0 && -f $out ]]; then
        sha256sum "$out" >> "$work/objects.sha256"
        if [[ $role == neon ]]; then
            # The first measured compile also overwrites a warm object.
            cp "$out" "$work/working/$unit.o"
        fi
    fi
    [[ $status == 0 && $producer == 'buster tape' ]] || exit 77
    exit 0
fi

[[ $# == 5 || $# == 6 ]]
work=$(realpath "$1")
bin=$(realpath "$2")
rad=$(realpath "$3")
sqlite=$(realpath "$4")
fixtures=$(realpath "$5")
pairs=${6:-12}
[[ $pairs =~ ^[1-9][0-9]*$ ]]
: "${EXCLUSIVE_OWNER:?}" "${EXCLUSIVE_TITLE:?}" "${EXCLUSIVE_LINK:?}"
mkdir "$work/working"
printf 'unit\tround\tbuild\texit\tproducer\n' > "$work/routes.tsv"
script=$(realpath "$0")
lock="$HOME/buster-fast-bench/exclusive.sh"
if [[ ! -x $lock ]]; then lock=${BUSTER_MEASURE_LOCK:?set a run wrapper on this host}; fi
if [[ -n ${BUSTER_WALL_TIMER:-} ]]; then
    printf 'unit\tround\tbuild\telapsed_ns\tuser_us\tsys_us\n' > "$work/wall.tsv"
fi
units=(sqlite raddbg metagen server radbin radlink assets synthetic intrinsic)
for i in "${!units[@]}"; do
    unit=${units[i]}
    for ((round=0; round<=pairs; ++round)); do
        order=(base neon)
        if ((round > 0 && (i + round) % 2 == 0)); then order=(neon base); fi
        admitted=1
        for role in "${order[@]}"; do
            status=0
            "$lock" timeout -k 5 60 bash "$script" --sample "$work" "$bin" "$rad" "$sqlite" \
                "$fixtures" "$unit" "$round" "$role" >> "$work/lock.log" 2>&1 || status=$?
            if [[ $status == 77 && $round == 0 ]]; then
                admitted=0
            elif [[ $status != 0 ]]; then
                printf 'Sample failed: %s/%s/%s (%s)\n' "$unit" "$round" "$role" "$status" >&2
                exit 1
            fi
        done
        if [[ $admitted == 0 ]]; then
            printf '%s: excluded, see routes.tsv\n' "$unit"
            break
        fi
    done
done
