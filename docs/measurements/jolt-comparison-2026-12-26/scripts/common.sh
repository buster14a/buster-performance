# Sourced by the holds. Every command runs in a fresh process on CPU 2, under perf stat, rounds interleaved.
set -euo pipefail
cd "$(dirname "$0")"
T=/dev/shm/jolt-study-claude; mkdir -p $T raw
CC=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | head -1 || true); [ -n "$CC" ] || CC=$(command -v clang)
say() { echo "## $*"; }
state() { say "$(date -u +%FT%TZ) $1"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; }
# one NAME EVENTS CMD...: appends "name <tab> event <tab> count <tab> running%" lines
one() { local name=$1 events=$2; shift 2
    taskset -c 2 perf stat -x, -e "$events" -o $T/p "$@" >/dev/null 2>$T/err || { echo "FAILED $name" >&2; cat $T/err >&2; exit 1; }
    awk -F, -v n="$name" 'NF > 4 && $1 !~ /^#/ { print n "\t" $3 "\t" $1 "\t" $5 }' $T/p; }
E1=cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,duration_time
E2=L1-icache-load-misses:u,L1-dcache-load-misses:u,instructions:k
