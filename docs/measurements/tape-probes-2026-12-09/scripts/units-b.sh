#!/usr/bin/env bash
# units-all.sh: musl's units, Lua's and sqlite3.c under plain, -Wall and -g, 300 units a hold
cd -- "$(dirname -- "$0")"
L=~/buster-fast-bench/4250-claude/lists
X=~/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=claude-tape-probes EXCLUSIVE_TITLE='tape path scaling probes' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntrHihLRyddv51fbsu
for variant in plain wall g; do
    case $variant in plain) flags='' ;; wall) flags='-Wall' ;; g) flags='-g' ;; esac
    for c in sqlite lua; do
        $X timeout -k 5 150 ./units.sh ./compiler-5edd8062.baked $L/$c.A units-b-$c-$variant.tsv 1 100 "$flags"
    done
    for first in 1 301 601 901 1201; do
        $X timeout -k 5 200 ./units.sh ./compiler-5edd8062.baked $L/musl.A units-b-musl-$variant.tsv $first $((first + 299)) "$flags"
    done
done
echo done > units-b.done
