#!/bin/bash
# pstat.sh NAME COMPILER INPUT FLAG EVENTS...: perf stat of the header pass alone (perf stat --control with an ack
# FIFO; the compiler enables the counters around the pass), 20 links an event group, all under one lock hold.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
name=$1; compiler=$2; input=$3; flag=$4; envset=$5; shift 5
cat > prof/$name.pstat.all.sh <<RUN
#!/bin/bash
cd ~/buster-fast-bench/4359-claude
rm -f prof/$name.pstat
d=\$(mktemp -d /dev/shm/claude-4359-pstat.XXXX)
for group in $*; do
    for i in \$(seq 20); do
        rm -f \$d/ctl \$d/ack; mkfifo \$d/ctl \$d/ack
        env $envset BUSTER_PERF_CTL=\$d/ctl BUSTER_PERF_ACK=\$d/ack perf stat -x, -D -1 --control fifo:\$d/ctl,\$d/ack -e \$group -o \$d/out taskset -c 2 ./compiler-$compiler link-foreign $flag --lanes 1 \$(cat inputs/$input.args) > /dev/null 2>&1
        grep -v "^#" \$d/out | grep -v "^\$" >> \$d/all
    done
done
python3 - \$d/all > prof/$name.pstat <<PY
import sys, collections
s = collections.Counter(); n = collections.Counter()
for line in open(sys.argv[1]):
    f = line.strip().split(",")
    if len(f) > 2 and f[0] not in ("<not counted>", "<not supported>"):
        s[f[2]] += float(f[0]); n[f[2]] += 1
for k in s: print(f"{s[k] / n[k]:.0f},{k},{n[k]}")
PY
rm -rf \$d
RUN
chmod +x prof/$name.pstat.all.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./prof/$name.pstat.all.sh
