#!/bin/bash
# hp.sh RESULTS COUNT [TRIES RUNS SHOW]: the harness on the suspects of a campaign, 200 at a time
cd /tmp/claude-0/s/784911910304/scratchpad/t/ordfz
n=$(basename $1 .txt); d=w3/h.$n; rm -rf $d; mkdir -p $d
grep "^bad [0-9]* f" $1 | awk '{print $2,$3}' > $1.sus; split -l 200 -d -a 4 $1.sus $d/p
ls $d | grep "^p" | xargs -P 4 -I{} sh -c "PART=.$n.{} python3 harm5.py $2 ${3:-20000} ${4:-1500} < $d/{} > $d/{}.out 2>&1; rm -f w3/harm.$n.{}*"
cat $d/*.out > $1.out; rm -rf $d
echo "suspects $(wc -l < $1.sus): no allowed order does the same: $(grep "no allowed" $1.out | awk '{s+=$7;t+=$9} END {print s" of "t}')"; grep "^[0-9]\|rror" $1.out | head -${5:-40}
