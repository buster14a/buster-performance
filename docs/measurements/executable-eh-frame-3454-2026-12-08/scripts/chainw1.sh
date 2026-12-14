#!/bin/bash
# ew1 (the hybrid: the walk counts and leaves masks, one vector entries pass) against eb1 (main 6f306817 and the
# benchmark's shape rows), five placements each; gate gw1, three rounds.
cd ~/buster-fast-bench/3453-claude-epic || exit 1
rm -f eh/chainw1.status
until [ -f eh/mkw-eb1.status ]; do sleep 10; done
eh/mkw.sh ew1 6f3068177af1433a31534b6bf546e29a71418b90 ew1.patch
if [ "$(cat eh/mkw-eb1.status)" = ok ] && [ "$(cat eh/mkw-ew1.status)" = ok ]; then
    eh/gatew.sh gw1 3 eb1 ew1
fi
echo done > eh/chainw1.status
