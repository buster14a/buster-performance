#!/bin/bash
# matched.sh: head with its warm section moved so that the seven tracked functions sit where base has them, one hold a pad
cd ~/buster-fast-bench/5836-claude; until grep -q ^done re.out 2>/dev/null; do sleep 3; done
for p in 1056 3168; do EXCLUSIVE_OWNER=claude-5836 EXCLUSIVE_TITLE="Wavefront: refuse skipped tokens (#5836)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5836 RAW=-matched ~/buster-fast-bench/exclusive.sh timeout 118 ./pairm.sh 21 4 $p; echo "matched $p exit $?"; done > ma.out 2> ma.err; echo done >> ma.out
