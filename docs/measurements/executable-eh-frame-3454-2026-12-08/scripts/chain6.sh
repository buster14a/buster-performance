#!/bin/bash
# eh5 (main's plain loop in front, the general reader from the first other group, CIEs parsed last) against eb0 and
# eh4; gate ge5, three rounds. Waits for the closure's chain.
cd ~/buster-fast-bench/3453-claude-epic || exit 1
rm -f eh/chain6.status
until [ -f chainc2.status ]; do sleep 10; done
eh/mke.sh eh5 eb8621e6007f74b33963585bd5dd4d010f0982d9 eh5.patch
if [ "$(cat eh/mke-eh5.status)" = ok ]; then
    eh/rune.sh ge5 3 eb0 eh4 eh5
fi
echo done > eh/chain6.status
