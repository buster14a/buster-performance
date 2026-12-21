# common.sh: what every script here shares; sourced from the work directory, inside a hold of the lock.
# The cohort runner, its counter sets and its reductions are all-core-design-672-2026-11-12's (allcore.c, common.sh).
W=$HOME/buster-fast-bench/scaling8-claude
BIN=$W/bin
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
SHM=/dev/shm/scaling8-claude
# The arena census's sqlite3.c command line (wavefront-5267-5283-arena-census-2026-12-17, run_part_b_real_8core.sh).
SQLITE_OPTIONS=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
SQLITE_BYTES=9507037
CPUS_1=2
CPUS_1B=5
CPUS_2=2,3
CPUS_4=0,1,2,3
CPUS_8=0,1,2,3,4,5,6,7
EVENTS_BASIC=cycles@0@0@u,instructions@0@1@u,cycles@0@0@k,instructions@0@1@k,l2_dram@4@100000865@a,aperf@13@1@a,mperf@13@2@a
EVENTS_TD=clk@4@76@u,dispatched@4@7aa@u,retired_ops@4@c1@u,frontend_slots@4@1000001a0@u,backend_slots@4@100001ea0@u
EVENTS_LAT=clk@4@76@u,load_not_complete@4@a2d6@u,l1_fills@4@ff43@u,l1_fills_dram@4@843@u,l1_fills_l3@4@243@u
EVENTS_MEM=l2_dram@4@100000865@u,l2_dram@4@100000865@k,l2_l3@4@100000265@u,pf_fills_dram@4@85a@u,mispredicts@4@c3@u
events_of()
{
    case $1 in
        basic) echo "$EVENTS_BASIC" ;;
        td) echo "$EVENTS_TD" ;;
        lat) echo "$EVENTS_LAT" ;;
        mem) echo "$EVENTS_MEM" ;;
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
        w1b) echo "$CPUS_1B" ;;
        w2) echo "$CPUS_2" ;;
        w4) echo "$CPUS_4" ;;
        w8) echo "$CPUS_8" ;;
        *) echo "unknown workers in $1" >&2; return 1 ;;
    esac
}
strays()
{
    ps -eo psr=,pcpu=,pid=,etimes=,comm= --sort=-pcpu | awk -v when="$3" '$2 > 50 && $5 != "ps" { print when, "cpu", $1, "pcpu", $2, "pid", $3, "seconds", $4, $5 }' >> "$1/$2.strays.txt"
    return 0
}
# counted OUT LABEL COMMAND...: COMMAND under the memory controllers' and the package's counters (every CPU).
counted()
{
    local out=$1 label=$2 result; shift 2
    : > "$out/$label.strays.txt"
    strays "$out" "$label" before
    perf stat -a -x, -o "$out/$label.umc.csv" -e "$UMC" -e "$ENERGY" -- "$@"
    result=$?
    strays "$out" "$label" after
    return $result
}
# thp_prefix LABEL: the runner's prefix for a label's page policy (its second dotted part): thp runs as the host is
# set (transparent huge pages `always`), nothp under PR_SET_THP_DISABLE, which the runs inherit through fork and exec.
thp_prefix()
{
    local policy=${1#*.}; policy=${policy%%.*}
    case $policy in
        thp) echo "" ;;
        nothp) echo "$BIN/thpoff" ;;
        *) echo "unknown page policy in $1" >&2; return 1 ;;
    esac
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
