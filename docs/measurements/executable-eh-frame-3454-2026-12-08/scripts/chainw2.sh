#!/bin/bash
# eb2: main 6f306817 with the benchmark's shape rows, the count over every atom before the entries. Then ew2 (the
# walk's marks a byte a fixup, the walk out of line, the references four at a time as the group needs) if its patch is
# there, and gate gw2, three rounds.
cd ~/buster-fast-bench/3453-claude-epic || exit 1
rm -f eh/chainw2.status
TREE=eb1 eh/mkw.sh eb2 6f3068177af1433a31534b6bf546e29a71418b90 eb2.patch
until [ -f eh/ew2.patch ]; do sleep 10; done
TREE=ew1 eh/mkw.sh ew2 6f3068177af1433a31534b6bf546e29a71418b90 ew2.patch
if [ "$(cat eh/mkw-eb2.status)" = ok ] && [ "$(cat eh/mkw-ew2.status)" = ok ]; then
    eh/gatew.sh gw2 3 eb2 ew2
fi
echo done > eh/chainw2.status
