#!/bin/bash
# ew3 (ew2 with the walk's fixup columns taken from the atom's first, one index for them and the marks, which are
# always given) at five placements, against eb2; gate gw3, three rounds.
cd ~/buster-fast-bench/3453-claude-epic || exit 1
rm -f eh/chainw3.status
TREE=ew1 eh/mkw.sh ew3 6f3068177af1433a31534b6bf546e29a71418b90 ew3.patch
if [ "$(cat eh/mkw-ew3.status)" = ok ]; then
    eh/gatew.sh gw3 3 eb2 ew3
fi
echo done > eh/chainw3.status
