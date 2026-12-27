#!/bin/bash
# line.sh LINK DIR...: on the 9700X, the holds of several comparisons in turn, with one job in the line at a time and others first
cd "$HOME/buster-fast-bench" || exit 1
export EXCLUSIVE_OWNER=claude-6269 EXCLUSIVE_LINK="$1" EXCLUSIVE_TITLE="Move of files and names: no slower? One job at a time (#6269)"; shift
option() { case "$1" in *-linker-*) echo --linker;; *-sweep-*) echo --sweep;; *-times-*) echo --build-times;; esac; }
# A sweep has a line of its own for all sessions, so its own command takes its holds, one after the other, while nothing else of this waits.
sweep() { (cd "$1" && ./wf_bench --sweep run . >> run.log 2>&1) && touch "$1/finished"; }
finished() {
    [ -e "$1/finished" ] && return 0
    case "$1" in *-sweep-*) return 1;; esac
    (cd "$1" && BUSTER_SWEEP_LOCK=/bin/false BUSTER_SWEEP_PAUSE=0 ./wf_bench "$(option "$1")" run . 2>/dev/null | grep -q ': finished') && touch "$1/finished"
}
hold() { case "$1" in *-sweep-*) sweep "$1";; *) (cd "$1" && "$HOME/buster-fast-bench/exclusive.sh" ./wf_bench "$(option "$1")" hold . >> run.log 2>&1);; esac; }
turn() { local i; for i in $(seq 1 60); do pgrep -x flock > /dev/null || break; sleep 5; done; }
failures=0; left=("$@")
while [ $failures -lt 3 ] && [ ${#left[@]} -gt 0 ]; do
    left=(); for d in "$@"; do finished "$d" || left+=("$d"); done
    for d in "${left[@]}"; do
        turn
        if hold "$d"; then failures=0; else failures=$((failures + 1)); fi
        sleep 10
    done
done
date -u +"ended %F %T, $failures failures in a row, ${#left[@]} left"
