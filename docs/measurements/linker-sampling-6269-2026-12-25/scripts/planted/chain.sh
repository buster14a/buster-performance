#!/bin/bash
# chain.sh NAME DIR...: runs comparisons of wf_bench --linker that have one row each, two of them in one hold, until each has its
# answer. Each hold gives a row one cell, as the tool's own holds do. The frozen tool itself says when a comparison is finished.
cd "$HOME/buster-fast-bench/claude-6269-planted" || exit 1
name=$1; shift
export EXCLUSIVE_OWNER=claude-6269 EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6322
export EXCLUSIVE_TITLE="wf_bench --linker: planted delays, $name (#6269)"
finished() { (cd "$1" && BUSTER_SWEEP_LOCK=/bin/false BUSTER_SWEEP_PAUSE=0 ./wf_bench --linker run . 2>/dev/null | grep -q 'linker: finished'); }
failures=0
while [ $failures -lt 3 ]; do
    left=()
    for d in "$@"; do
        [ -e "$d/finished" ] || { finished "$d" && touch "$d/finished"; }
        [ -e "$d/finished" ] || left+=("$(find "$d/raw" -name '*.raw' | wc -l) $d")
    done
    [ ${#left[@]} -eq 0 ] && break
    mapfile -t next < <(printf '%s\n' "${left[@]}" | sort -n -s | head -2 | cut -d' ' -f2)
    if "$HOME/buster-fast-bench/exclusive.sh" bash -c 'for d in "$@"; do (cd "$d" && ./wf_bench --linker hold . >> run.log 2>&1) || exit 1; done' hold "${next[@]}"; then failures=0; else failures=$((failures + 1)); fi
    sleep 30
done
echo "chain $name: $([ $failures -lt 3 ] && echo finished || echo stopped)"
