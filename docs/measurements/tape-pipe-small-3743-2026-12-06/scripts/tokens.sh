#!/bin/bash
# tokens.sh CORPUS...: each unit's tape tokens (main's one-thread compile with --time-stages, untimed, one lock hold),
# to results/tokens.CORPUS: the list's line index and the count (0 where the path left the unit). A window is 16,384.
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    local corpus i line
    mkdir -p $T/tokens
    for corpus in "$@"; do
        i=0
        while read -r line; do
            n=$(cd $T/tokens && taskset -c 3 $line --time-stages 2>&1 | awk '$1 == "time-process" && $2 == "tokens" { print $3 }')
            echo "$i ${n:-0}"
            i=$((i + 1))
        done < $W/lists/$corpus.main.one > $W/results/tokens.$corpus
    done
}
export -f inner
$LOCK timeout -k 5 300 bash -c ". $W/scripts/common.sh; $(declare -f inner); inner $*"
for corpus in "$@"; do
    awk -v c=$corpus '{ w = $2 == 0 ? 0 : int(($2 + 16383) / 16384); n[w] += 1 } END { for (k in n) print c, "windows", k, "units", n[k] }' $W/results/tokens.$corpus | sort -k3,3n
done
