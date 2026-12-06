#!/bin/bash
# summarize.sh NAME: the medians of results/NAME's rounds 1 and up (round 0 is a warm-up): wall ms (runlist's or
# runjobs's), task-clock ms (every thread's CPU time), user cycles, user instructions, kernel cycles, context switches.
set -euo pipefail
. "$(dirname "$0")/common.sh"
R=$W/results/$1
median() { sort -g | awk '{ v[NR] = $1 } END { if (NR % 2) print v[(NR + 1) / 2]; else print (v[NR / 2] + v[NR / 2 + 1]) / 2 }'; }
field() { awk -F, -v e="$1" '$3 == e { print $1 }' "${@:2}"; }
printf 'set\tconfiguration\trounds\twall ms\tmin\tmax\ttask-clock ms\tcycles:u\tinstructions:u\tcycles:k\tcontext-switches\tfailed\n'
for d in $(ls -d $R/*/ | sort); do
    set=$(basename $d)
    [ "$set" = census ] && continue
    for tag in $(ls $d | sed -n 's/\.wall\.0$//p' | sort); do
        walls=$(ls $d/$tag.wall.* | grep -v '\.wall\.0$')
        perfs=$(ls $d/$tag.perf.* | grep -v '\.perf\.0$')
        ms=$(for f in $walls; do awk '{ print $2 / 1e6 }' $f; done)
        printf '%s\t%s\t%s\t%.3f\t%.3f\t%.3f' "$set" "$tag" "$(echo "$walls" | wc -l)" "$(echo "$ms" | median)" "$(echo "$ms" | sort -g | head -1)" "$(echo "$ms" | sort -g | tail -1)"
        for event in task-clock cycles:u instructions:u cycles:k context-switches; do
            printf '\t%s' "$(for f in $perfs; do field "$event" "$f"; done | median)"
        done
        printf '\t%s\n' "$(for f in $walls; do awk '{ print $4 }' $f; done | sort -u | tr '\n' ' ')"
    done
done
