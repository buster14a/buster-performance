#!/bin/bash
# census.sh NAME LABEL...: each corpus's list by each binary, one thread and piped (CPUs 3 and 11), untimed, with the
# tape path's log of reasons; then each unit's object and reason compared with LABEL's one-thread compile's.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1
shift
labels=("$@")
r=$W/results/$name/census
mkdir -p $r
inner()
{
    snapshot before
    local corpus label mode o log
    for corpus in empty lua musl sqlite; do
        for label in "${labels[@]}"; do
            for mode in one pipe; do
                o=$T/census/$name/$corpus/$label.$mode
                rm -rf "${o:?}"
                mkdir -p $o
                # (The raw log on tmpfs and the paths taken out into the record's: the 9700X's /home could not
                # rename over a file on 2026-12-06, its btrfs metadata full, so nothing there is edited in place.)
                log=$T/census/$name/$corpus.$label.$mode.bails
                : > $log
                BUSTER_TEST_TAPE_BAILS=$log taskset -c 3,11 $W/runlist -C $o -s $r/$corpus.$label.$mode.status $W/lists/$corpus.$label.$mode > /dev/null
                sed "s|$T/bin/[^ ]*||" $log > $r/$corpus.$label.$mode.bails
            done
        done
    done
    snapshot after
}
export -f inner snapshot
export W T r name
export LABELS="${labels[*]}"
$LOCK timeout -k 15 540 bash -c 'labels=($LABELS); inner' > $r/hold.log 2>&1
first=${labels[0]}
for corpus in empty lua musl sqlite; do
    for label in "${labels[@]}"; do
        for mode in one pipe; do
            [ "$label.$mode" = "$first.one" ] && continue
            a=$T/census/$name/$corpus/$first.one b=$T/census/$name/$corpus/$label.$mode
            objects=$(diff -rq $a $b > /dev/null && echo same || echo DIFFER)
            reasons=$(cmp -s <(sort $r/$corpus.$first.one.bails) <(sort $r/$corpus.$label.$mode.bails) && echo same || echo DIFFER)
            statuses=$(cmp -s <(cut -d' ' -f1,2 $r/$corpus.$first.one.status) <(cut -d' ' -f1,2 $r/$corpus.$label.$mode.status) && echo same || echo DIFFER)
            echo "$corpus $label.$mode against $first.one: objects $objects ($(ls $b | wc -l) files), reasons $reasons ($(wc -l < $r/$corpus.$label.$mode.bails) lines), statuses $statuses"
        done
    done
done | tee $r/compare.txt
rm -rf "${T:?}/census/$name"
