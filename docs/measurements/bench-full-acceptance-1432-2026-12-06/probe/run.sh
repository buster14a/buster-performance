#!/bin/sh
# Runs the PMU nesting probe on one CPU: 2 outer (profile_time_one) counters alone, plus 2 inner (the lexer
# benchmark's), 4 outer (time-runs around measure-tier1-rows) alone, 4 outer plus 2 inner (the requested block's
# lexer row), and 4 outer plus 1 inner; each for 65 ms (Tier 0's lexer) and 12 ms (--tier1's).
set -u
dir=$(dirname "$0")
echo "nmi_watchdog=$(cat /proc/sys/kernel/nmi_watchdog 2>&1) perf_event_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid) mux_ms=$(cat /sys/bus/event_source/devices/cpu/perf_event_mux_interval_ms 2>&1)"
uname -r
for ms in 65 12; do
    for combo in "2 0" "2 2" "4 0" "4 1" "4 2"; do
        set -- $combo
        taskset -c 2 "$dir/pmu_nest" "$1" "$2" "$ms"
        echo
    done
done
