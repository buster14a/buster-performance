#!/bin/bash
cd ~/buster-fast-bench/6298-claude
export EXCLUSIVE_OWNER=claude-6298 EXCLUSIVE_TITLE="Wavefront Opt: loops together (#6298)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6306
for p in 48 0; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash -c 'for n in lua st rad loops; do [ -f res3/$n.p'$p'.txt ] && grep -q "# end" res3/$n.p'$p'.txt || ./hold3.sh $n '$p' 10 main fix lay lay2=lay fix2=fix main2=main; done' > log4.$p 2>&1 < /dev/null; echo "all $p exit $?"
done
echo finished
