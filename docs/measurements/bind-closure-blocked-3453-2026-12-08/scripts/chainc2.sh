#!/bin/bash
# The closure's rows on #4470's head f974b156: cb0 (the rows alone), ch1 (the filter behind 16 compared names) and ch2
# (the filter for every name); gate gc2, two rounds.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainc2.status
until [ -f chainc1.status ]; do sleep 10; done
M=f974b156d09b37a6280529cd88b1baa068a00f3f
./mkb.sh ch2 $M ch2.patch
if [ "$(cat mkb-cb0.status)" = ok ] && [ "$(cat mkb-ch2.status)" = ok ]; then
    ./gatec.sh gc2 2 cb0 ch1 ch2 > gatec-gc2.log 2>&1
fi
echo done > chainc2.status
