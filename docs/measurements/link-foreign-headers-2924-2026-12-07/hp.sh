#!/bin/bash
# hp.sh: main and the head of the header-pass change, built and gated on the three shapes.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
./mk3.sh m2 75a8ad935 || true
./mk3.sh hp 75a8ad935 hp.patch || true
[ "$(cat mk-m2.status)" = ok ] && [ "$(cat mk-hp.status)" = ok ] || { echo build > hp.done; exit 1; }
./tw4.sh g8 m2 hp
echo done > hp.done
