#!/bin/bash
# selfrun.sh: buster's own compiler linked with the default options and with --merge-strings, and its own suites run by each
cd ~/buster-fast-bench/5899-claude; D=/dev/shm/5899-claude; mkdir -p $D
./head-16 $(cat lines/line-buster_self) -o $D/self-default 2>/dev/null; ./head-16 --merge-strings $(cat lines/line-buster_self) -o $D/self-merged 2>/dev/null
for p in self-default self-merged; do for t in test-link test-import test-executable test-lanes; do (cd $D && timeout 60 ./$p $t > $p.log 2>&1; echo "$p $t exit $? $(tail -1 $p.log | cut -c1-80)"); done; done
rm -r $D
