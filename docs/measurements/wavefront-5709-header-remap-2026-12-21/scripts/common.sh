# common.sh: what every script here shares; sourced from the work directory, inside a hold of the lock.
# The cohort runner and its counter sets are all-core-design-672-2026-11-12's (allcore.c), as in
# wavefront-5268-eight-workers-2026-12-21 and wavefront-5709-warm-reset-page-policy-2026-12-21.
W=$HOME/buster-fast-bench/hdr5709-claude
BIN=$W/bin
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
SHM=/dev/shm/hdr5709-claude
# The sqlite gate's options for shell.c (wf_gates.c), which bench-warm takes as they are.
OPTIONS=(-I"$sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
CPUS_1=2
CPUS_8=0,1,2,3,4,5,6,7
EVENTS_BASIC=cycles@0@0@u,instructions@0@1@u,cycles@0@0@k,instructions@0@1@k,l2_dram@4@100000865@a,aperf@13@1@a,mperf@13@2@a
events_of()
{
    case $1 in
        basic) echo "$EVENTS_BASIC" ;;
        *) echo "unknown counters $1" >&2; return 1 ;;
    esac
}
UMC=amd_umc/umc_cas_cmd.rd/,amd_umc/umc_cas_cmd.wr/,amd_umc/umc_data_slot_clks.all/,amd_umc/umc_mem_clk/
ENERGY=power/energy-pkg/
export LC_ALL=C
cpus_of()
{
    case ${1##*.} in
        w1) echo "$CPUS_1" ;;
        w8) echo "$CPUS_8" ;;
        *) echo "unknown workers in $1" >&2; return 1 ;;
    esac
}
strays()
{
    ps -eo psr=,pcpu=,pid=,etimes=,comm= --sort=-pcpu | awk -v when="$3" '$2 > 50 && $5 != "ps" { print when, "cpu", $1, "pcpu", $2, "pid", $3, "seconds", $4, $5 }' >> "$1/$2.strays.txt"
    return 0
}
# thp OUT LABEL WHEN: the kernel's huge-page and fault counters (global; the lock keeps other work off the host).
thp()
{
    { echo "## $3"; grep -E '^(thp_|pgfault |pgmajfault )' /proc/vmstat; } >> "$1/$2.vmstat.txt"
}
# counted OUT LABEL COMMAND...: COMMAND under the memory controllers' and the package's counters (every CPU), with the
# kernel's huge-page counters read before and after.
counted()
{
    local out=$1 label=$2 result; shift 2
    : > "$out/$label.strays.txt"
    : > "$out/$label.vmstat.txt"
    strays "$out" "$label" before
    thp "$out" "$label" before
    perf stat -a -x, -o "$out/$label.umc.csv" -e "$UMC" -e "$ENERGY" -- "$@"
    result=$?
    thp "$out" "$label" after
    strays "$out" "$label" after
    return $result
}
idle()
{
    perf stat -a -x, -o "$1/$2.umc.csv" -e "$UMC" -e "$ENERGY" -- sleep "$3"
}
# hold_notes OUT WHEN: the lock's holder, the busiest processes and the load, inside the hold.
hold_notes()
{
    { echo "## $2 $(date -u +%FT%TZ)"; head -1 /var/lib/buster-9700x/owner; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; cat /proc/loadavg; } >> "$1/hold.txt"
}
