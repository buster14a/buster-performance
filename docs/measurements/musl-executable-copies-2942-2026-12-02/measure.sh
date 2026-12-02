#!/bin/bash
# The historical ab.sh's CPU-wide work loop with checked compiles and a balanced schedule.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")"
root=$PWD
source scripts/musl-common.sh
[[ ${#files[@]} == 1336 ]]
pilot_units=(aio/aio.c aio/aio_suspend.c complex/__cexp.c conf/sysconf.c ipc/msgctl.c)
whole_events='{cycles:k,cycles:u,instructions:u},page-faults,iTLB-load-misses'
legacy_events='{cycles:u,instructions:u,L1-icache-load-misses:u,r81:u}'

work()
{
    local compiler=$1 workload=$2 object=$3 unit
    if [[ $workload == musl || $workload == verify ]]; then
        for unit in "${files[@]}"; do
            if [[ $workload == verify ]]; then
                rm -f "$object"
            fi
            if ! taskset -c 2 "$root/waitall" "$compiler" "${options[@]}" -c "$unit" -o "$object"; then
                printf 'Compile failed: %s (%s)\n' "$unit" "$compiler" >&2
                return 1
            fi
            if [[ $workload == verify ]]; then
                sha256sum "$object"
            fi
        done
    else
        taskset -c 2 "$root/waitall" "$compiler" "${options[@]}" -c "$musl/src/$workload" -o "$object"
    fi
}

if [[ $1 == --work ]]; then
    work "$2" "$3" "$4"
    exit
fi

mode=$1
label=$2
out=$root/raw/$label
mkdir "$out"
exec > "$out/run.log" 2>&1
scratch=$(mktemp -d /dev/shm/buster-2942.XXXXXXXX)
object=$scratch/unit.o
host_state()
{
    date -u
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -10 || true
    cat /var/lib/buster-9700x/owner
}
finish()
{
    local status=$?
    host_state >> "$out/host.txt"
    rm -f "$object"
    if [[ $mode == page-size && -d $scratch/copies ]]; then
        rm -f "$scratch"/copies/{0,1,2,3,4}.compiler
        rmdir "$scratch/copies"
    fi
    rmdir "$scratch"
    printf '%s\n' "$status" > "$out/status"
}
trap finish EXIT
host_state > "$out/host.txt"
[[ ${BUSTER_9700X_HELD:-} == 1 && $(uname -n) == benchpress ]]
{
    uname -r
    perf version
    findmnt -no FSTYPE --target "$root"
    cat /sys/kernel/mm/transparent_hugepage/enabled
    printf '%s\n' "${options[@]}"
} > "$out/environment.txt"
printf '%s\n' "${files[@]}" > "$out/corpus-order.txt"

check_perf()
{
    local file=$1 events=$2
    awk -F',' -v events="$events" '
        BEGIN {
            gsub(/[{}]/, "", events);
            n = split(events, list, ",");
            for (i = 1; i <= n; ++i) required[list[i]] = 1;
        }
        /^#/ || NF == 0 { next }
        {
            if (!($3 in required) || seen[$3]++ || $1 !~ /^[0-9]+$/ || $4 !~ /^[0-9]+$/ || $4 <= 0 || $5 != "100.00") {
                print "Invalid or multiplexed perf row in " FILENAME ": " $0 > "/dev/stderr";
                bad = 1;
            }
            ++count;
        }
        END { exit bad || count != n }
    ' "$file"
}

measure()
{
    local workload=$1 phase=$2 round=$3 slot=$4 compiler=$5
    local file="$out/$phase-$round-$slot.csv"
    printf '%s\t%s\t%s\t%s\t%s\n' "$workload" "$phase" "$round" "$slot" "${compiler#"$root/"}" >> "$out/order.tsv"
    taskset -c 4 perf stat -C 2 --no-scale -x, -e "$whole_events" -o "$file" -- \
        bash "$root/measure.sh" --work "$compiler" "$workload" "$object"
    check_perf "$file" "$whole_events"
    printf '%s\t%s\t%s\n' "$phase" "$round" "$slot" >> "$out/succeeded.tsv"
    if [[ $workload != musl ]]; then
        local digest
        digest=$(sha256sum "$object" | cut -d' ' -f1)
        printf '%s\t%s\n' "$workload" "$digest" >> "$out/objects.tsv"
    fi
}

copy_set()
{
    local folder=$1; shift
    mkdir "$folder"
    local slot=0 compiler
    local -A inodes=()
    for compiler in "$@"; do
        cp --reflink=auto -p "$compiler" "$folder/$slot.compiler"
        sync "$folder/$slot.compiler"
        cmp "$compiler" "$folder/$slot.compiler"
        local inode
        inode=$(stat -Lc '%d:%i' "$folder/$slot.compiler")
        [[ -z ${inodes[$inode]:-} && $inode != "$(stat -Lc '%d:%i' "$compiler")" ]]
        inodes[$inode]=1
        local digest
        digest=$(sha256sum "$folder/$slot.compiler" | cut -d' ' -f1)
        printf '%s\t%s\t%s\n' "$slot" "$inode" "$digest" >> "$out/copies.tsv"
        if [[ $mode != page-size ]]; then
            "$root/page-residency" evict "$folder/$slot.compiler" > "$out/residency-fresh-$slot.tsv"
        fi
        ((slot += 1))
    done
}

williams()
{
    local workload=$1 phase=$2 folder=$3 count=$4 read_sample=$5
    local -a pattern=(0 1 4 2 3)
    if [[ $count == 3 ]]; then
        pattern=(0 1 2)
    fi
    local round position offset slot
    for ((round = 0; round < 2 * count; ++round)); do
        for ((position = 0; position < count; ++position)); do
            offset=$position
            if ((round >= count)); then offset=$((count - 1 - position)); fi
            slot=$(((pattern[offset] + round) % count))
            "$read_sample" "$workload" "$phase" "$round" "$slot" "$folder/$slot.compiler"
        done
    done
}

paired()
{
    local phase=$1 name=$2
    local -a pair=("$3" "$4")
    local round slot
    for ((round = 0; round < 10; ++round)); do
        for slot in "$((round % 2))" "$((1 - round % 2))"; do
            measure musl "$phase" "$round" "$slot" "$root/copies/$name/${pair[slot]}.compiler"
        done
    done
}

process_sample()
{
    local unit=$1 phase=$2 round=$3 slot=$4 compiler=$5 events=${6:-$legacy_events}
    local file="$out/$phase-$round-$slot.csv"
    taskset -c 2 "$root/waitall" perf stat --no-scale -x, -e "$events" -o "$file" -- \
        "$compiler" "${options[@]}" -c "$musl/src/$unit" -o "$object"
    check_perf "$file" "$events"
    local digest
    digest=$(sha256sum "$object" | cut -d' ' -f1)
    printf '%s\t%s\t%s\t%s\n' "$phase" "$round" "$slot" "$digest" >> "$out/objects.tsv"
}

process_events()
{
    local unit=$1
    local -a pattern=(0 1 3 2)
    local -a groups=(
        "$legacy_events"
        '{cycles:u,instructions:u,r1060:u,r164:u}'
        '{r82:u,r83:u,r10000188e:u,r20000048f:u}'
    )
    local group round position slot
    for group in "${!groups[@]}"; do
        for ((round = 0; round < 40; ++round)); do
            for position in 0 1 2 3; do
                slot=$(((pattern[position] + round) % 4))
                process_sample "$unit" "events-$group" "$round" "$slot" "$folder/$slot.compiler" "${groups[group]}"
            done
        done
    done
    [[ $(wc -l < "$out/objects.tsv") == 480 ]]
    [[ $(cut -f4 "$out/objects.tsv" | sort -u | wc -l) == 1 ]]
}

evict_target()
{
    local target_file=$1 control_file=$2
    "$root/page-residency" check "$target_file" > "$out/target-before.tsv"
    "$root/page-residency" check "$control_file" > "$out/control-before.tsv"
    "$root/page-residency" evict "$target_file" > "$out/target-evicted.tsv"
    "$root/page-residency" check "$control_file" > "$out/control-unchanged.tsv"
}

paired_events()
{
    local phase=$1
    local -a pair=("$2" "$3")
    local -a groups=("$legacy_events" '{r82:u,r83:u,r10000188e:u,r20000048f:u}')
    local group round slot
    for group in "${!groups[@]}"; do
        for ((round = 0; round < 20; ++round)); do
            for slot in "$((round % 2))" "$((1 - round % 2))"; do
                process_sample aio/aio.c "$phase-$group" "$round" "$slot" "${pair[slot]}" "${groups[group]}"
            done
        done
    done
}

verify_page_slots()
{
    local phase=$1 slot label expected
    for slot in 0 1 2 3 4; do
        label=$phase-$slot
        capture_maps "$label" "$folder/$slot.compiler"
        expected=base
        if [[ $phase != base && ( $slot == 0 || $slot == 2 ) ]]; then expected=huge; fi
        # Verify the full start/checker span for treated slots, and zero
        # present huge executable ranges for the controls.
        awk -v expected="$expected" -v start="$hot_begin" -v end="$hot_end" '
            $4 == "huge" {
                seen = 1;
                if (strtonum($1) <= start && strtonum($2) >= end) covered = 1;
            }
            END { exit expected == "huge" ? !covered : seen }
        ' "$out/$label.pmds.tsv"
        cmp "$out/base-0.sha256" "$out/$label.sha256"
    done
}

mkdir -p "$root/copies"
folder=$root/copies/$label
case $mode in
    pilot)
        compiler=$root/base2/build/compiler
        copy_set "$folder" "$compiler" "$compiler" "$compiler"
        for unit in "${pilot_units[@]}"; do
            for slot in 0 1 2; do work "$folder/$slot.compiler" "$unit" "$object"; done
            williams "$unit" "${unit//\//-}" "$folder" 3 measure
        done
        awk -F'\t' 'seen[$1] && seen[$1] != $2 { exit 1 } { seen[$1] = $2 }' "$out/objects.tsv"
        [[ $(wc -l < "$out/succeeded.tsv") == 90 ]]
        ;;
    natural)
        compiler=$root/base2/build/compiler
        copy_set "$folder" "$compiler" "$compiler" "$compiler" "$compiler" "$compiler"
        for slot in 0 1 2 3 4; do work "$folder/$slot.compiler" musl "$object"; done
        williams musl natural "$folder" 5 measure
        [[ $(wc -l < "$out/succeeded.tsv") == 50 ]]
        ;;
    verify)
        set_name=$3
        for slot in 0 1 2 3 4; do
            work "$root/copies/$set_name/$slot.compiler" verify "$object" > "$out/objects-$slot.txt"
            [[ $(wc -l < "$out/objects-$slot.txt") == 1336 ]]
            cmp "$out/objects-0.txt" "$out/objects-$slot.txt"
        done
        ;;
    units)
        set_name=$3
        folder=$root/copies/$set_name
        for unit in "${pilot_units[@]}"; do
            for slot in 0 1 2 3 4; do work "$folder/$slot.compiler" "$unit" "$object"; done
            williams "$unit" "${unit//\//-}" "$folder" 5 process_sample
        done
        awk -F'\t' 'seen[$1] && seen[$1] != $4 { exit 1 } { seen[$1] = $4 }' "$out/objects.tsv"
        [[ $(wc -l < "$out/objects.tsv") == 250 ]]
        ;;
    refault)
        set_name=$3
        target=$4
        control=$5
        [[ $target =~ ^[0-4]$ && $control =~ ^[0-4]$ && $target != "$control" ]]
        target_file=$root/copies/$set_name/$target.compiler
        control_file=$root/copies/$set_name/$control.compiler
        for compiler in "$target_file" "$control_file"; do work "$compiler" musl "$object"; done
        paired before "$set_name" "$target" "$control"
        evict_target "$target_file" "$control_file"
        for compiler in "$target_file" "$control_file"; do work "$compiler" musl "$object"; done
        "$root/page-residency" check "$target_file" > "$out/target-warm.tsv"
        paired after "$set_name" "$target" "$control"
        [[ $(wc -l < "$out/succeeded.tsv") == 40 ]]
        ;;
    events)
        fin=$root/fin/build/compiler
        finoff=$root/finoff/build/compiler
        copy_set "$folder" "$fin" "$finoff" "$fin" "$finoff"
        for slot in 0 1 2 3; do work "$folder/$slot.compiler" aio/aio.c "$object"; done
        process_events aio/aio.c
        ;;
    event-refault)
        target_file=$root/copies/events-a/0.compiler
        control_file=$root/copies/events-a/2.compiler
        cmp "$target_file" "$control_file"
        for compiler in "$target_file" "$control_file"; do work "$compiler" aio/aio.c "$object"; done
        paired_events before "$target_file" "$control_file"
        evict_target "$target_file" "$control_file"
        for compiler in "$target_file" "$control_file"; do work "$compiler" aio/aio.c "$object"; done
        "$root/page-residency" check "$target_file" > "$out/target-warm.tsv"
        paired_events after "$target_file" "$control_file"
        [[ $(wc -l < "$out/objects.tsv") == 160 ]]
        [[ $(cut -f4 "$out/objects.tsv" | sort -u | wc -l) == 1 ]]
        ;;
    page-size)
        source ./mapping-functions.sh
        export BUSTER_EXECUTABLE_HUGE_PAGES=0
        printf 'BUSTER_EXECUTABLE_HUGE_PAGES=%s\n' "$BUSTER_EXECUTABLE_HUGE_PAGES" >> "$out/environment.txt"
        cat /sys/kernel/mm/transparent_hugepage/shmem_enabled > "$out/shmem-enabled.txt"
        grep -Fq '[never]' "$out/shmem-enabled.txt"
        [[ $(findmnt -no FSTYPE --target "$scratch") == tmpfs ]]
        [[ -x ./collapse && -x ./page-pmds ]]
        compiler=$root/base2/build/compiler
        readelf -lW "$compiler" > "$out/segments.txt"
        readelf -SW "$compiler" > "$out/sections.txt"
        read -r hot_begin hot_end < <(awk '
            $2 == ".text.buster_start" { start = strtonum("0x" $4) }
            $2 == ".text.buster_checker" { end = strtonum("0x" $4) + strtonum("0x" $6) }
            END { if (start && end > start) print start, end }
        ' "$out/sections.txt")
        folder=$scratch/copies
        copy_set "$folder" "$compiler" "$compiler" "$compiler" "$compiler" "$compiler"
        for slot in 0 1 2 3 4; do work "$folder/$slot.compiler" musl "$object"; done
        verify_page_slots base
        williams musl page-base "$folder" 5 measure
        for slot in 0 2; do
            collapse_ranges "$folder/$slot.compiler" "$out/segments.txt" > "$out/collapse-$slot.txt"
            [[ $(grep -c '1 collapsed, 0 refused' "$out/collapse-$slot.txt") == 18 ]]
        done
        for slot in 0 1 2 3 4; do work "$folder/$slot.compiler" musl "$object"; done
        verify_page_slots promoted
        williams musl page-mixed "$folder" 5 measure
        verify_page_slots final
        [[ $(wc -l < "$out/succeeded.tsv") == 100 ]]
        ;;
    *) exit 2 ;;
esac
