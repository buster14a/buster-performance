#!/bin/bash
# chain9.sh: placement variants of the base (main with #4525): the gate's build with 1 and with 3 unused functions ahead
# of the vector path, each against the base's own gate build. What the columns read between builds of the same code.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain9.status
./mk2.sh gbase9p1 tree-c - 1 1
./mk2.sh gbase9p3 tree-c - 1 3
cat mk-gbase9p1.status mk-gbase9p3.status
if [ "$(cat mk-gbase9p1.status)" = ok ]; then ./tgate.sh t8 5 gbase9 gbase9p1; fi
if [ "$(cat mk-gbase9p3.status)" = ok ]; then ./tgate.sh t9 5 gbase9 gbase9p3; fi
for t in t8:gbase9p1 t9:gbase9p3; do python3 tgate_table.py ${t%%:*} gbase9 ${t##*:} > ${t%%:*}.md; python3 rest_table.py ${t%%:*} gbase9 ${t##*:} > ${t%%:*}-rest.md; done
echo done > chain9.status
