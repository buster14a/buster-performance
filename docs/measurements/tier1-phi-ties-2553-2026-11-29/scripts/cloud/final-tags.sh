#!/usr/bin/env bash
S=/tmp/claude-0/-home-user/df9fcf9e-b1ce-56aa-9817-5ce73d395774/scratchpad
for w in t-main2 t-head2; do
    (cd $S/$w && BUSTER_BUILD_DEFINES=-DBUSTER_TIER1_MEASURE_KINDS=1 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > $S/$w-build.log 2>&1; echo "exit $?" >> $S/$w-build.log; cp -L build/compiler $S/bin/$w)
done
cd $S
bin/measure.sh bin/t-main2 m-main2 > m-main2.log 2>&1; echo "exit $?" >> m-main2.log
bin/measure.sh bin/t-head2 m-head2 > m-head2.log 2>&1; echo "exit $?" >> m-head2.log
echo final-done
