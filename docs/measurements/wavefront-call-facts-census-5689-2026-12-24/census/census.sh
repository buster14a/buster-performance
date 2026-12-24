#!/bin/bash
# census.sh W: counts of the four large units, before and after inlining, in parallel; then compares the census's set of functions with the objects'
W=$1; cd $W; mkdir -p out
for n in sqlite3 lnk radbin raddbg; do for way in pre post; do
    ./bin/wf_call_facts --list --emitted out/$n.$way.emitted $n.$way=dumps/$n.$way.wfir > out/$n.$way.md 2> out/$n.$way.tsv || echo FAIL $n.$way &
    while [ $(jobs -rp | wc -l) -ge 4 ]; do wait -n; done
done; done; wait
for n in sqlite3 lnk radbin raddbg; do
    nm obj/$n.o | awk '$2 ~ /[TtWw]/ && $1 ~ /^[0-9a-f]+$/ {print $3}' | sort -u > out/$n.nm; sort -u out/$n.post.emitted > out/$n.em
    echo "$n: object $(wc -l < out/$n.nm), census $(wc -l < out/$n.em), only in the object $(comm -23 out/$n.nm out/$n.em | wc -l), only in the census $(comm -13 out/$n.nm out/$n.em | wc -l): $(comm -13 out/$n.nm out/$n.em | head -5 | tr '\n' ' ')"
done
