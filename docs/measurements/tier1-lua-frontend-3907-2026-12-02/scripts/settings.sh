export EXCLUSIVE_OWNER=codex-3907 EXCLUSIVE_TITLE='Tier 1 Lua front end (#3907)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3907
export BENCH_CPU=2
export INPUTS=${BUSTER_3907_INPUTS:-$HOME/buster-fast-bench/3910-claude/inputs}
export LC_ALL=C
lock=$HOME/buster-fast-bench/exclusive.sh
snapshot_load() {
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10p'
}
