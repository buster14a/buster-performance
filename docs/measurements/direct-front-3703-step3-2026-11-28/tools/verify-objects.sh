#!/bin/bash
# verify-objects.sh: after the reference build, the corpus's objects by the change and by main (5fec6ce).
S=/scratch
until grep -q "the build took" $S/base-build.log || ! pgrep -f "[b]uster-base/build/cmake" > /dev/null; do sleep 5; done
tail -1 $S/base-build.log | cut -c1-200
cd $S/t
/home/user/buster-base/build/compiler test-direct 2>&1 | tail -1
echo "== sqlite3.c"; ./sq.sh
echo "== musl"; ./musl.sh $S/t/musl-out
echo "== tests"; ./dir.sh $S/t/tests-out tests.list
echo "== differential"; cd /home/user/buster && ./build/compiler test-direct --differential --jobs 4 --direct-floor 260 tests 2>&1 | tail -2
