#!/bin/bash
# The closure's rows on #4470's head f974b156: cb0 (the rows alone) and ch1 (the filter behind 16 compared names).
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainc1.status
M=f974b156d09b37a6280529cd88b1baa068a00f3f
./mkb.sh cb0 $M cb0.patch
./mkb.sh ch1 $M ch1.patch
if [ "$(cat mkb-cb0.status)" = ok ] && [ "$(cat mkb-ch1.status)" = ok ]; then
    ./gatec.sh gc1 2 cb0 ch1 > gatec-gc1.log 2>&1
fi
echo done > chainc1.status
